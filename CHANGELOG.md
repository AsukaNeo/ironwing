# Changelog

## Unreleased

- **New menus.** The title card is a list on a slanted panel with the logo on
  the right: Play, Update (when there is one), Settings, More Ports and Exit
  to Windows. The settings tabs run across the top, so LB and RB move left and
  right along them. The text fits itself to the window, and the settings are
  regrouped.
- **F10 opens on the controls card**, as a quick reference. A or Enter goes on
  to the settings; B, Esc or F10 closes it.
- Changes made in game are saved when you close the menu.
- Fixed the title card being skipped when Enter or A was still held from
  starting the game, and keys pressed quickly in the menus getting lost.
- The About tab shows every row again; the last ones had been cut off.

## 1.0.1 (2026-12-25)

- **Update button.** The title card shows when a newer release is out and can
  download and install it for you, keeping your settings. Settings > System >
  Updates: Notify (the default), Auto or Off. This version is the last one you
  need to fetch by hand.
- **Fixed short freezes on Vulkan.** Saving the shader cache could hold the
  picture for up to a second; it's now done in the background.
- **Sound filters follow the game.** The game's own low-pass and equalizer
  settings are applied.
- **Fixed a possible sound freeze** when a sound stopped at just the wrong
  moment, and made 3D sound take less CPU time.
- **Steadier long sessions.** The game's memory could run out of bookkeeping
  after tens of thousands of small allocations.
- Several smaller kernel and audio fixes from upstream toolkit work.

## 1.0.0 (2026-12-23)

The first full release.

- Fixed a freeze and crash in long sessions: when a sound stopped at just the
  wrong moment, the game's sound engine could lock up, stopping the picture,
  and later close the game.
- Later starts hitch less: the Vulkan pipelines the game needs are remembered
  on your PC and built in the background at the next start.
- Vulkan builds new effects' pipelines on worker threads, so they stutter
  less the first time they appear.

## 0.9.2-beta (2026-12-23)

- Smoother in heavy scenes, boosts and gunfire: a frame that's only a few
  milliseconds late now shows at once, instead of being held for a whole
  extra frame (up to a fifth of the frames in busy scenes were).
- The game no longer burns a CPU core waiting on the GPU, which helps when
  other programs are busy.
- Known: freezes or crashes can still happen now and then. Please report
  any you hit.

## 0.9.1-beta (2026-12-23)

- Boosting no longer drags the frame rate down, even with other programs
  busy on the PC.
- Fixed a freeze where the game slowed to a crawl and never recovered
  (CRI's sound streaming hitting an error).
- The controls appear on screen during a mission (Settings > Controls >
  Controls on screen), and the corner card no longer flickers on and off.
- Sound keeps up better when the PC is busy.
- The screen stays awake while you play, and the last 20 play logs are kept.
- Known: freezes may still happen now and then. Please report any you hit.

## 0.9.0-beta (2026-12-15)

The first public build.

- GunValkyrie's title screens, stage menu and missions on the GPU (Vulkan by
  default, Direct3D 11 optional), up to 8x the Xbox's resolution, with SMAA,
  FSR 1, sharpening and HUD upscaling.
- Modern and Original control schemes, keyboard, optional mouse aim, a look
  up/down option and a controls card in Settings > Controls.
- Fixed on the way: menus flashing old frames, the picture freezing on every
  boost dash, sound effects playing as noise, and a hang while loading.
- Known: the game can still freeze or close now and then. That's the main
  thing to fix before 1.0.
