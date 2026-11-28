// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "OriginalWalking.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <windows.h>

namespace sprint118 {
// TTWVR's player movement and sprint charge callbacks. A manual sprint always
// sees the original multiplier, recovery clamp and AP rate.
using Debit=bool (__cdecl*)(void*,float);
inline Debit debit=nullptr;
using ReadAP=float (__cdecl*)(void*);
inline ReadAP readAP=nullptr;
inline thread_local bool freeStart=false;
inline std::atomic<float> minimumToContinue{.5f};
inline std::atomic<float> multiplier{walk::fullSprintMultiplier}, costFraction{1.f};
static_assert(std::atomic<float>::is_always_lock_free && sizeof(multiplier)==4 && alignof(decltype(multiplier))>=4);

inline void configure(bool owned=false,float effort=1.f,bool consumeAP=true) {
    const auto tuning=walk::sprintTuning(owned,effort,consumeAP);
    minimumToContinue.store(owned && !consumeAP ? std::numeric_limits<float>::lowest() : .5f,std::memory_order_relaxed);
    multiplier.store(tuning.multiplier,std::memory_order_relaxed);
    costFraction.store(tuning.costFraction,std::memory_order_relaxed);
}
// Only the addon's own toggle may start with an empty AP bar. A physical
// controller click from any other caller/thread keeps TTWVR's eligibility check.
inline bool toggle(bool (__cdecl* nativeToggle)(),bool allowEmpty) {
    freeStart=allowEmpty;
    const bool active=nativeToggle();
    freeStart=false;
    return active;
}
inline float __cdecl entryAP(void* actor) {
    return freeStart ? 1.f : readAP(actor);
}
inline bool __cdecl limitRecovery(void* actor,float amount) {
    return costFraction.load(std::memory_order_relaxed)>0.f && debit(actor,amount);
}
inline bool __cdecl charge(void* actor,float amount) {
    const float fraction=costFraction.load(std::memory_order_relaxed);
    return fraction>0.f && debit(actor,amount*fraction);
}
inline std::uint32_t address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }
inline std::uint32_t operand(const unsigned char* p) {
    std::uint32_t value;
    std::memcpy(&value,p,sizeof(value));
    return value;
}
inline void setOperand(unsigned char* p,std::uint32_t value) {
    std::memcpy(p,&value,sizeof(value));
}
// Called once on the game thread for the fingerprinted 1.1.8 host. Validate
// every instruction and relocated target before changing the sprint code.
inline bool install(unsigned char* host) {
    auto speed=host+0x40b303, recovery=host+0x40be1f, drain=host+0x40be75;
    auto nativeDebit=host+0x40bbb0;
    const unsigned char mulss[]{0xf3,0x0f,0x59,0x05};
    auto minimum=host+0x40bee6, entry=host+0x40c4ba, nativeRead=host+0x40afb0;
    const unsigned char movss[]{0xf3,0x0f,0x10,0x05};
    const auto matches=[](const unsigned char* call,const unsigned char* target) {
        return call[-1]==0x56 && call[0]==0xe8 && address(call+5)+operand(call+1)==address(target);
    };
    auto constant=host+0xc07b70;
    if (std::memcmp(speed,mulss,sizeof(mulss)) || operand(speed+4)!=address(constant) ||
        std::memcmp(constant,&walk::fullSprintMultiplier,sizeof(float)) ||
        std::memcmp(minimum,movss,sizeof(movss)) || operand(minimum+4)!=address(host+0xa4d9cc) ||
        *reinterpret_cast<const float*>(host+0xa4d9cc)!=.5f ||
        !matches(recovery,nativeDebit) || !matches(drain,nativeDebit) || !matches(entry,nativeRead)) return false;

    DWORD old,unused;
    const auto span=static_cast<SIZE_T>(entry+5-speed);
    if (!VirtualProtect(speed,span,PAGE_EXECUTE_READWRITE,&old)) return false;
    debit=reinterpret_cast<Debit>(nativeDebit);
    readAP=reinterpret_cast<ReadAP>(nativeRead);
    setOperand(entry+1,reinterpret_cast<std::uintptr_t>(&entryAP)-address(entry+5));
    setOperand(minimum+4,address(&minimumToContinue));
    setOperand(speed+4,address(&multiplier));
    setOperand(recovery+1,reinterpret_cast<std::uintptr_t>(&limitRecovery)-address(recovery+5));
    setOperand(drain+1,reinterpret_cast<std::uintptr_t>(&charge)-address(drain+5));
    FlushInstructionCache(GetCurrentProcess(),speed,span);
    VirtualProtect(speed,span,old,&unused);
    return true;
}
}
