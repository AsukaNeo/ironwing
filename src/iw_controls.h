/* iw_controls.h - the Original and Modern control schemes (iw_controls.c). */
#ifndef IW_CONTROLS_H
#define IW_CONTROLS_H

/* Hook the pad report and the key map, and add the Control scheme and
 * Controls reference rows to the settings menu (reads the ini). Once, early
 * in WinMain. */
void iw_controls_init(void);

#endif
