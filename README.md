<p align="center">
  <img src="assets/ironwing-logo.png" alt="IronWing" width="720">
</p>

<p align="center">
  <b>A recompilation of <i>GunValkyrie</i> for the original Xbox, running natively on Windows.</b><br>
  You bring your own copy of the game.
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/ironwing/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/AsukaNeo/ironwing?include_prereleases&label=download&color=37c8dc"></a>
  <img alt="Version: 0.9 beta" src="https://img.shields.io/badge/version-0.9%20beta-orange">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-blue">
  <img alt="Original: Xbox" src="https://img.shields.io/badge/original-Xbox-107C10">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <a href="https://decompbuddy.com/games/gunvalkyrie-ironwing-xbox"><img alt="Listed on Decomp Buddy" src="https://decompbuddy.com/badge.svg"></a>
  <a href="https://decompbuddy.com/games/gunvalkyrie-ironwing-xbox?install"><img alt="Install With Decomp Buddy" src="https://decompbuddy.com/install-button.svg"></a>
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/ironwing/releases"><b>Download</b></a>
  &nbsp;·&nbsp; <a href="#getting-started">Getting started</a>
  &nbsp;·&nbsp; <a href="#controls">Controls</a>
  &nbsp;·&nbsp; <a href="#settings">Settings</a>
  &nbsp;·&nbsp; <a href="#if-something-goes-wrong">Troubleshooting</a>
  &nbsp;·&nbsp; <a href="https://github.com/AsukaNeo/ironwing/issues">Report a bug</a>
  &nbsp;·&nbsp; <a href="#more-ports">More ports</a>
  &nbsp;·&nbsp; <a href="https://ko-fi.com/asukaneo">Support on Ko-fi</a>
</p>

> [!WARNING]
> **Beta (0.9).** The missions play, with music, speech and sound effects, at up to
> 60 fps. **The main problem left before 1.0 is freezing:** now and then the
> game can freeze or close, most often during loading or in long sessions.
> Save often, and if it happens to you, please
> [open an issue](https://github.com/AsukaNeo/ironwing/issues) with
> `xbox_kernel.log` attached.

## About

*GunValkyrie* (2002) is Smilebit's steampunk shooter for the original Xbox:
Kelly and Saburouta fly jet-pack suits through a planet overrun by insects,
boosting, quick-turning and gunning their way to a high score. **IronWing**
turns the game's own Xbox code into C and compiles it for a modern PC, so it
runs natively, no emulator, with higher resolutions and modern controls on
top. Nothing from the game is included here.

## What you get

| | Xbox | IronWing |
|---|---|---|
| Resolution | 640x480 | Up to 5120x3840 |
| Frame rate | Up to 60 | Up to 60, plus optional frame generation |
| Image options | None | Anisotropic filtering, sharpening, SMAA or FXAA, AMD FSR 1 upscaling, HUD upscaling |
| Display | Your TV | Windowed or fullscreen |
| Controls | Stick clicks for boost, quick turn and napalm | The original layout, or a modern one with those moves on the shoulder buttons; keyboard and optional mouse aim |
| Saves | The console's hard drive | A `saves` folder next to the exe |

## Status

- ✅ The title screens, the stage menu and the missions, with music, speech and sound effects
- ✅ GPU renderer (Vulkan, or Direct3D 11 from the settings) with the game's lighting, bump-mapped water and boost blur, up to 8x the Xbox's resolution
- ✅ Original and Modern control schemes, the keyboard, optional mouse aim, a look up/down option (the game only aims like a flight stick), and the controls on screen during a mission
- ✅ A title screen and a settings menu (also over the game on F10) shared by every AsukaNeo port, with prompts for Xbox and PlayStation pads or the keyboard
- 🚧 **Freezes:** the game can stop now and then, most often while loading or after a long session. This is the main thing to fix before 1.0
- 🚧 Saving hasn't been tested much yet: keep a copy of the `saves` folder

It has only been tested on an NVIDIA GeForce RTX 5080. Reports from other
graphics cards are very welcome.

## Getting started

**What you need:**

- *GunValkyrie* for the original Xbox, the **North American release**, as a
  disc image (`.iso`) or its files (`default.xbe` and the rest of the disc)
- 64-bit Windows 10 or 11 and a graphics card that does Vulkan 1.3 (or
  Direct3D 11)
- About 1 GB of free disk space if you start from a disc image, which is
  unpacked next to the exe

Only this release works, because IronWing is built from its exact program. You
can check your copy before downloading:

| | |
|---|---|
| Region | North America |
| Title ID | 5345000B |
| `default.xbe` SHA-1 | `ed24196edf52103d03bd294c123ae0ad2e41d346` |

**Then:**

1. Grab the latest `IronWing-…-windows-x64.zip` from
   [Releases](https://github.com/AsukaNeo/ironwing/releases) and unzip it
   wherever you like (not Program Files).
2. Run `ironwing.exe` and point it at your disc image or `default.xbe`, or
   drop either onto the exe. It checks that it's the right release first. A
   disc image is unpacked into a `game` folder next to the exe; a folder of
   game files is used where it is.
3. You'll land on the title card: Play, Settings or Exit.

To update, unzip the new version over the old one. Your saves and settings stay
put.

## Controls

Any Xbox-style controller works, and so do the DualShock 4 and DualSense. The
game's three signature moves are on the stick clicks: push the left stick and
click it for a **boost dash**, push the right stick and click it for a **quick
turn**, click both for **GV Napalm**. LT jumps (again in the air for a rocket
boost), RT fires, and the face buttons pick weapons.

**Modern** (the default) keeps all of that and adds:

| Button | Does |
|---|---|
| LB | Boost dash, in the left stick's direction (forward when it's at rest) |
| RB | Quick turn, toward the right stick (a turn-around when it's at rest) |
| LB + RB | GV Napalm |
| Back | Map |
| D-pad down | Mission timer |

**Original** is the game's own layout. Switch under Settings > Controls, where
a drawn card shows the chosen layout.

**Controls on screen:** in a mission the chosen layout's controls sit beside
the picture when the window is wider than the 4:3 picture, or in a small card
in its top-left corner when there's no room (widescreen, or a 4:3 window). The
card hides while the game is paused. Turn it off under Settings > Controls.

**Keyboard (Modern):** WASD move, arrow keys aim, Space jump, Right Ctrl fire,
Shift boost dash, Q quick turn, F napalm, 1-4 weapons, Tab map, T timer, Enter
or Esc pause, Backspace back. **Mouse aim** is off by default; switched on, the
mouse aims, left click fires, right click is quick turn and the side button
dashes. F9 lets go of the mouse.

| Key | What it does |
|---|---|
| F10, or Back+Start | Settings menu |
| Alt+Enter or F11 | Windowed or fullscreen |
| F12 | Screenshot |

## Settings

Press **F10**, or **Back+Start** on the pad, at any time, or choose Settings on
the title card:

- **Fullscreen**, **VSync**, **Scale** (fit, integer or stretch) and the
  **Filter** used to scale the picture to your window
- **Renderer**: Vulkan (the default) or Direct3D 11 on the GPU, or the
  console's way on the CPU
- **Render resolution**: up to 8x the Xbox's (5120x3840)
- **Anisotropic filtering** up to 16x, **Sharpening** (AMD FidelityFX CAS),
  **Anti-aliasing** (SMAA or FXAA), **FSR 1** as the window filter, **HUD and
  menu upscaling** (Super-xBR) and **Brightness**
- **Frame generation** and an **FPS counter**
- **Controls**: the scheme (Modern or Original), **Look up/down** (Standard,
  the default, or the game's Flight), **Mouse aim**, **Controls on screen**
  and the controls card
- **Rumble**, an extra **stick dead zone** for worn sticks, and **square
  stick**, which stretches a modern pad's diagonals to the corners the way the
  original Xbox pad reached them
- **PlayStation pads**: DualShock 4 and DualSense work directly, by USB or
  Bluetooth, with rumble. Auto (the default) ignores them while an Xbox pad,
  Steam Input or DS4Windows is connected, so one pad never counts twice. The
  PS button opens the settings menu.
- **Master volume**, for everything the game plays
- **Take screenshot**, **Save settings**, **Exit to Windows**

Settings that only take effect when the game starts offer a restart.
Everything is saved to `ironwing.ini` next to the exe.

## If something goes wrong

**It froze or closed.** That's the main known problem in this beta. Please
open an [issue](https://github.com/AsukaNeo/ironwing/issues) saying where it
happened (which stage, loading or playing, how long you'd been playing) and
attach `xbox_kernel.log` and, if there is one, `ironwing_stall.txt`, both next
to `ironwing.exe`. Each start replaces the log, so grab it before you run the
game again. Please don't attach game files.

**Windows or my antivirus warns about the exe.** The exe isn't code signed, so
SmartScreen may say it's from an unknown publisher (More info → Run anyway).
Windows 11's Smart App Control blocks unsigned programs outright, so you'd have
to turn it off. You can always [build it yourself](#building-it-yourself).

**"Not the supported version".** Only the North American release works,
because IronWing is built from that exact program.

**The picture is wrong or slow.** Try the other renderer: Settings > Graphics >
Renderer, Direct3D 11.

**I want to go back to the default settings.** Delete `ironwing.ini`.

**Where are my saves?** In the `saves` folder next to the exe. Copy it along
when you move or update.

## Building it yourself

You need [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)
with **Desktop development with C++**, [CMake](https://cmake.org/download/),
[Python 3.8+](https://www.python.org/downloads/) with `capstone`
(`py -3 -m pip install capstone`) and [Git for Windows](https://git-scm.com/download/win).

1. Clone this repository, and next to it the toolkit at its supported version,
   with this project's patch:
   ```bash
   git clone --branch v0.19.0 https://github.com/sp00nznet/xboxrecomp.git
   cd xboxrecomp && git apply ../ironwing/patches/xboxrecomp-local.patch
   ```
2. Put your game in `ironwing/game` (`default.xbe` and the rest of the disc's
   files).
3. In Git Bash, in `ironwing`: `./lift.sh` turns the game's code into C in
   `src/recomp/gen/` (about 10 minutes). It is made from your copy and never
   committed.
4. `cmake -S . -B build -A x64`, then
   `cmake --build build --config Release --target ironwing`.
5. Run `build/Release/ironwing.exe`.

For testing, `./run.sh <name>` runs the build with its log in
`logs/<name>.log`. The scripts in `tools/debug` drive the game with a scripted
pad (`drive.sh`, `boost.sh`), show what each thread is doing (`sample.py`) and
read a stall report (`stall.py`). Release zips come from
`tools/make_release.py`, which builds with `IW_RELEASE=ON` and checks that no
piece of the game's program is inside the exe.

## More ports

The other Xbox games I've recompiled to run natively on Windows. Each one
needs your own copy of the game.

| Port | Plays |
|---|---|
| [Exonerated](https://github.com/AsukaNeo/Exonerated) | *Deathrow* |
| [Aggro Royale](https://github.com/AsukaNeo/aggro-royale) | *Aggressive Inline* |
| [AgesGT Offline](https://github.com/AsukaNeo/agesgt-offline) | *Sega GT Online* |
| [Famous Biker 2](https://github.com/AsukaNeo/famous-biker-2) | *Dave Mirra Freestyle BMX 2* |
| [BMX After Dark](https://github.com/AsukaNeo/bmx-after-dark) | *BMX XXX* |
| [Titanium Legion](https://github.com/AsukaNeo/titanium-legion) | *Steel Battalion* (alpha in progress: the first mission plays) |
| [Swords to a Gunfight 2](https://github.com/AsukaNeo/swordstoagunfight2) | *Unreal Championship 2* (beta) |

All of them, new ones included, are listed at
[github.com/AsukaNeo](https://github.com/AsukaNeo). In the game,
**Settings > About** has the same links.

## Credits

- **[xboxrecomp](https://github.com/sp00nznet/xboxrecomp)** by sp00nz and
  contributors, the base this project is built on
- **[xemu](https://github.com/xemu-project/xemu)**, the reference for Xbox
  hardware behaviour
- aknavj's [xboxrecomp fork](https://github.com/aknavj/xboxrecomp), for the
  Direct3D 11 back end, and apexJCL's, for the square stick and lifter fixes
- AMD's FidelityFX CAS
- **[Exonerated](https://github.com/AsukaNeo/Exonerated)** and
  **[AgesGT Offline](https://github.com/AsukaNeo/agesgt-offline)**, the ports
  this one follows

Licences and details for all of these are in [NOTICE](NOTICE).

## Support

If you'd like to support this and the other ports, you can buy me a coffee on
[Ko-fi](https://ko-fi.com/asukaneo).

## AI assistance

AI (**Claude Opus 5.5**) was used as a development assistant for the intensely time-consuming recompilation work, to make this project a reality sooner. Human-made decompilation projects are the gold standard. View the use of AI in this project in whatever way feels most appropriate to you.

## Legal

IronWing is an unofficial, free fan project. It isn't affiliated with,
endorsed by or sponsored by SEGA, Smilebit or Microsoft. *GunValkyrie* and
Xbox belong to their owners and are named only to say what this works with.
No logo, box art or other artwork from the game is used; the IronWing logo and
title art were made for this project.

**This repo** holds no game code, data or assets: only original source,
scripts and a patch against xboxrecomp.

**The download** holds the program, which contains code translated from the
game's executable, and no textures, models, sound, music, movies or disc files.
It does nothing without your own copy of the game, which it checks at every
start. Please don't ask for game files or disc images, and don't share them.

The MIT licence ([LICENSE](LICENSE), [NOTICE](NOTICE)) covers this project's
own code. The software comes as is, without warranty of any kind.

<p align="center">
  <img src="assets/asukaneo-mark.png" alt="AsukaNeo" width="96">
</p>
