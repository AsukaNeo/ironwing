/*
 * The game check: the program runs only on the player's own copy of the
 * supported GunValkyrie release (USA, title 5345000B, version 1).
 * The recompiled code is tied to that exact program, and the download holds
 * no game files, so a release build checks default.xbe before it starts.
 */
#ifndef IW_GAME_CHECK_H
#define IW_GAME_CHECK_H

#include <stddef.h>

/* The project's name: windows, messages, the saves folder. The ini and the
 * window title come from RECOMP_APP_NAME in CMakeLists.txt. */
#define IW_APP "IronWing"

/* SHA-1 of the supported default.xbe. build.bat checks the same value. */
#define IW_XBE_SHA1 "ed24196edf52103d03bd294c123ae0ad2e41d346"

/* 1 if `xbe` (the whole default.xbe, `size` bytes) is the supported release.
 * `found` receives its SHA-1 as 40 lower-case hex digits (empty if it could
 * not be computed); it must hold 41 characters. */
int iw_game_check(const void *xbe, size_t size, char found[41]);

#endif /* IW_GAME_CHECK_H */
