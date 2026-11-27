# TTWVR Physical Walking

Walk in place to move through Fallout. Point the **left stick** where you want to go and march. Your steps set the speed, including when moving sideways or backward. Center the stick to stop immediately.

**[Download the installable ZIP](https://github.com/ethanfel/TTWVR-Physical-Walking/releases/latest/download/TTWVR-Physical-Walking.zip)**

## Install

Start with Tale of Two Realities (TTWVR) **1.1.7 or 1.1.8** running through **OpenXR**. Windows and Linux/Proton use the same ZIP. On Linux, install it into the mod profile you already use to launch TTWVR under Proton.

Verified in-game on Windows with Quest 3 and Virtual Desktop’s VDXR runtime. Linux testing used Proton and a simulated OpenXR headset. An in-game headset test of this release on Linux is still pending.

1. In Mod Organizer 2, choose **Install a new mod from an archive**, select the downloaded ZIP, and enable **TTWVR Physical Walking** in your VR profile. For a manual install, extract the ZIP into Fallout New Vegas’s `Data` folder.
2. Launch TTWVR as usual and load a save. Hold the left stick forward and take a few steps in place. Stick-directed walking is enabled on first launch.

## Settings

Edit `NVSE/Plugins/TTWVRPhysicalWalking.ini` inside the installed mod and restart Fallout. For a manual install, the path starts at `Data`.

| Setting | Default | What it changes |
| --- | --- | --- |
| `Mode` | `Original` | Use the stick to choose direction. Choose `Physical` to march forward hands-free. |
| `VelocitySensitivity` | `2.5` | Raise it to travel faster with smaller steps. |
| `StrideSmoothingMs` | `220` | Evens out speed between footsteps. Set to `0` for the unsmoothed response. |
| `MinimumHeadMotion` | `0.0` | Raise it slightly if small head movements start you walking while the stick is held. |
| `StickDeadzone` | `0.15` | Requires 15% stick travel to choose a direction. Raise it if your stick drifts. |
| `AutoSprint` | `1` | Vigorous steps request sprint on TTWVR 1.1.8, subject to AP. Set to `0` for manual sprint. |
| `SprintVelocity` | `4.0` | Raise it to make automatic sprint harder to trigger. |
| `SprintDelayMs` | `0` | Milliseconds the sprint threshold must be met before automatic sprint starts. |

The tuning values under `[Original]` apply to stick-directed walking.

Inspired by ryansmith1129’s [Physical Walking for Blade & Sorcery](https://www.nexusmods.com/bladeandsorcery/mods/13940). [Advanced guide](ADVANCED.md) · [GPL-3.0-only](LICENSE)
