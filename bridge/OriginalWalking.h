// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Axis.h"

namespace walk {
struct OriginalOptions {
    double velocitySensitivity=2.5, minimumMotion=0., stickDeadzone=.15;
    bool autoSprint=true;
    double sprintVelocity=4., sprintDelay=0., strideSmoothing=.22;
};

struct DirectedStep {
    MovementStick stick{};
    double intensity=0.;
    bool sprint=false;
};

// Physical Walking 1.1 uses absolute headset travel and velocity, independently
// smoothed at 10/s. Stick magnitude is discarded after the direction deadzone.
struct OriginalWalking {
    double previous=-1., lastHeight=0., velocity=0., amplitude=0., instantaneous=0.;
    double sprintSince=-1.;
    double steadyPace=0., recentHeadSpeed=0., lastMotion=-1., startedMoving=-1.;

    // Average pace across the rise and fall of the head once walking. Use a
    // shorter velocity window to recognize a fresh start or a genuine stop.
    double smoothPace(double time, double dt, double headSpeed, double raw, double smoothing) {
        if (smoothing<=0.) return raw;
        if (dt<=0.) return steadyPace;
        recentHeadSpeed+=-std::expm1(-dt/.022)*(headSpeed-recentHeadSpeed);
        if (recentHeadSpeed>.03) {
            if (lastMotion<0. || time-lastMotion>.10) startedMoving=time;
            lastMotion=time;
        }
        const bool starting=startedMoving>=0. && time-startedMoving<.095;
        const bool still=lastMotion<0. || time-lastMotion>.065;
        if (raw==0. || (starting && raw>steadyPace)) {
            steadyPace=raw;
        } else {
            const double response=still && raw<steadyPace ? std::min(.016,smoothing) : smoothing;
            steadyPace+=-std::expm1(-dt/response)*(raw-steadyPace);
        }
        return steadyPace;
    }

    DirectedStep sample(double time, double height, float x, float y, bool eligible,
                        const OriginalOptions& options) {
        if (!eligible || !std::isfinite(time) || !std::isfinite(height)) {
            *this={};
            return {};
        }
        const double dt=time-previous, dy=std::abs(height-lastHeight);
        if (previous<0 || dt<0 || dt>.16 || dy>.12) {
            *this={};
            previous=time;
            lastHeight=height;
            return {};
        }
        if (dt>0) {
            const double weight=std::min(1.,dt*10.);
            instantaneous=options.velocitySensitivity*dy/dt;
            velocity+=weight*(instantaneous-velocity);
            amplitude+=weight*(3.*dy-amplitude);
            previous=time;
            lastHeight=height;
        }
        DirectedStep result;
        const double motion=velocity+amplitude;
        if (motion>=options.minimumMotion) result.intensity=std::min(1.2,motion*1.8);
        if (result.intensity<.03) result.intensity=0.;
        const double pace=smoothPace(time,dt,dt>0 ? dy/dt : 0.,result.intensity,options.strideSmoothing);
        const double magnitude=std::hypot(x,y);
        if (!std::isfinite(magnitude) || magnitude<=0. || magnitude<options.stickDeadzone || result.intensity==0.) {
            sprintSince=-1.;
            return result;
        }
        const double length=std::min(1.,pace); // TTWVR's controller axis is normalized.
        result.stick={float(x/magnitude*length),float(y/magnitude*length)};
        if (options.autoSprint && result.intensity>=1. && instantaneous>=options.sprintVelocity) {
            if (sprintSince<0) sprintSince=time;
            result.sprint=time-sprintSince>=options.sprintDelay;
        } else sprintSince=-1.;
        return result;
    }
};

// TTWVR toggles sprint. Act once per request and release only a sprint we started.
struct SprintOwnership {
    bool requested=false, owned=false;
    template<class Toggle>
    void update(bool want, bool active, Toggle toggle) {
        if (!active) owned=false;
        if (want!=requested) {
            if (want && !active) owned=toggle();
            if (!want && owned && active) toggle();
            if (!want) owned=false;
            requested=want;
        }
    }
};
}
