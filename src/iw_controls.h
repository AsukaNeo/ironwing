/* iw_controls.h - the Original and Modern control schemes (iw_controls.c). */
#ifndef IW_CONTROLS_H
#define IW_CONTROLS_H

/* Hook the pad report and the key map, and add the Control scheme and
 * Controls reference rows to the settings menu (reads the ini). Once, early
 * in WinMain. */
void iw_controls_init(void);

/* For the controls on screen (iw_help.c): the card of the scheme in use,
 * whether it is Modern, and whether Controls on screen is on. */
struct FbControlsCard;
const struct FbControlsCard *iw_controls_card(void);
int iw_controls_modern(void);
int iw_controls_onscreen(void);

#endif
