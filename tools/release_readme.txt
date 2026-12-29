IRONWING {version}
A recompilation of GunValkyrie for the original Xbox, running natively on
Windows.
https://github.com/AsukaNeo/ironwing

This is a BETA. The missions play with sound, but THE GAME CAN FREEZE OR
CLOSE NOW AND THEN, most often while loading or after a long session. That is
the main problem left before 1.0. Save often. If it happens, report it at
https://github.com/AsukaNeo/ironwing/issues with xbox_kernel.log (and
ironwing_stall.txt if there is one) from this folder. Never attach game files.

WHAT YOU NEED
  - Your own copy of GunValkyrie for the original Xbox, USA release: its disc
    image (.iso) or its files (default.xbe and the rest of the disc).
    Nothing from the game is included in this download.
  - Windows 10 or 11, 64-bit, and a graphics card with Vulkan 1.3 or
    Direct3D 11 (Settings > Graphics > Renderer).
  - An Xbox-style controller is recommended.

FIRST START
  1. Unzip this folder anywhere you like (not Program Files).
  2. Double-click ironwing.exe and choose your copy when it asks (or drop the
     disc image or game folder onto the exe). It checks that this is the
     supported release. A disc image is unpacked into the "game" folder here;
     a folder of game files is used where it is.
  3. Choose Play on the title card.

CONTROLS
  - Modern (the default): LB boost dash, RB quick turn, LB+RB GV Napalm, Back
    map, D-pad down mission timer. The game's own stick clicks still work.
    Original is the game's layout. Settings > Controls has both, a look
    up/down option and mouse aim (off by default).
  - Keyboard: WASD move, arrows aim, Space jump, Right Ctrl fire, Shift dash,
    Q quick turn, F napalm, 1-4 weapons, Tab map, T timer, Enter/Esc pause.

KNOWN PROBLEMS
  - Freezes or crashes now and then (see above).
  - Saving hasn't been tested much: keep a copy of the "saves" folder.

SETTINGS AND SAVES
  - F10 or Back+Start: settings (render resolution, renderer, filtering,
    controls), with Exit to Windows. F11 or Alt+Enter: windowed / full screen.
    F12: screenshot.
  - ironwing.ini, written next to the exe when you close the settings, holds them.
    Deleting it goes back to the defaults.
  - Saves are kept in the "saves" folder here; copy it to keep them when you
    update.

LEGAL
  IronWing is MIT-licensed open source (see the licenses folder). It is an
  independent fan project, not affiliated with SEGA, Smilebit or Microsoft. It
  contains no game data and works only with your own copy. Parts of the
  xboxrecomp toolkit compiled into it are LGPL-2.1 (from xemu); their source
  is available at https://github.com/sp00nznet/xboxrecomp and this project's
  patch at https://github.com/AsukaNeo/ironwing.
  msvcp140.dll, vcruntime140.dll and vcruntime140_1.dll are Microsoft's Visual
  C++ runtime, included unmodified.
