/*
 * IronWing's control schemes: GunValkyrie's own layout, or a modern one.
 *
 * The original game puts its three signature moves on the stick clicks:
 *
 *   boost dash / side-step   push the left stick, then click it in
 *   quick turn               push the right stick, then click it in
 *   GV Napalm                click both sticks in
 *
 * with LT jump (again in the air: rocket boost), RT fire, the face buttons
 * picking weapons, White the map and Black the mission timer. On a modern
 * pad White and Black are LB and RB, so the shoulders do almost nothing
 * while the hardest moves need a stick pressed in mid-push.
 *
 * Modern (the default) keeps everything the game teaches and adds:
 *
 *   LB          boost dash: the left-stick click, in the stick's direction,
 *               forward when the stick is at rest
 *   RB          quick turn: the right-stick click, toward the right stick,
 *               a turn-around when it is at rest
 *   LB + RB     GV Napalm: both clicks
 *   Back        the map (White), still Back in the menus
 *   D-pad down  the mission timer (Black), still down in the menus
 *
 * The stick clicks still work as they did. It is done on the finished USB
 * report (g_xbox_pad_report_hook, usb_gamepad.c), after the pad, keyboard,
 * mouse and any RECOMP_PAD_SCRIPT have gone in, so all of them get it.
 *
 * Keyboard, modern: WASD move, arrows aim, Space jump, Right Ctrl fire,
 * Shift dash, Q quick turn, F napalm, 1-4 the weapons (A B X Y), Tab map,
 * T timer, Enter or Esc pause, Backspace back. Original keeps the toolkit's
 * key map.
 *
 * Mouse aim is a switch of its own, off by default, so the pointer is never
 * taken unless the player asks: on, the toolkit's mouse layer (mkb_input.c)
 * aims with the mouse and hides and holds the pointer while the game has the
 * focus (F9 lets go, the settings menu gives it back). Left click fires;
 * right click is quick turn in Modern and jump in Original; mouse X1 dashes.
 *
 * Look up/down: the game aims like a flight stick (push the right stick up
 * to look down) and has no option to change it. Standard, the default, flips
 * the right stick's vertical axis in the report, so the pad, the arrow keys
 * and mouse aim all look up when pushed up; Flight leaves the game's own.
 *
 * Settings > Controls: Control scheme ([input] controls=modern or original,
 * IW_CONTROLS), Look up/down ([input] look=standard or flight, IW_LOOK) and
 * Mouse aim ([input] mouse_aim=1 or 0, IW_MOUSE_AIM) in ironwing.ini. The
 * Controls reference row shows the chosen scheme on a drawn pad, and
 * Controls on screen ([input] onscreen=1 or 0, IW_ONSCREEN) shows it beside
 * the picture in a mission (iw_help.c).
 */
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "input_map.h"
#include "mkb_input.h"
#include "fb_game.h"
#include "fb_ui.h"

#include "iw_controls.h"

extern void (*g_xbox_pad_report_hook)(int pad, uint8_t *report);
extern void (*g_xbox_keyboard_bindings_hook)(InputBindings *b);

enum { IW_ORIGINAL, IW_MODERN };
static volatile int s_scheme = IW_MODERN;
static volatile int s_mouse;            /* mouse aim, off until asked for */
enum { IW_LOOK_FLIGHT, IW_LOOK_STANDARD };
static volatile int s_look = IW_LOOK_STANDARD;

/* ---- the pad: the report the title reads ----------------------------------
 *
 * Report bytes (usb_gamepad.c): 2 the digital buttons (up 0x01, down 0x02,
 * left 0x04, right 0x08, Start 0x10, Back 0x20, left click 0x40, right click
 * 0x80), 4..11 the analog ones (A B X Y Black White LT RT), 12..19 the
 * sticks (LX LY RX RY, signed, up positive). */
enum { R_DIG = 2, R_A = 4, R_BLACK = 8, R_WHITE = 9, R_STICKS = 12 };
enum { D_DOWN = 0x02, D_BACK = 0x20, D_LCLICK = 0x40, D_RCLICK = 0x80 };

/* The game wants the stick pushed before it is clicked: the direction goes
 * in at once and the click this long after. Also the window in which LB and
 * RB pressed together count as GV Napalm rather than a dash or a turn. */
#define IW_CLICK_DELAY_MS 60
/* A stick nearer the middle than this is "at rest" (of 32767). */
#define IW_REST 9000

static int16_t stick(const uint8_t *r, int axis)
{
    int16_t v;
    memcpy(&v, r + R_STICKS + axis * 2, 2);
    return v;
}

static void set_stick(uint8_t *r, int axis, int16_t v)
{
    memcpy(r + R_STICKS + axis * 2, &v, 2);
}

static int at_rest(const uint8_t *r, int right)
{
    return abs(stick(r, right * 2)) < IW_REST && abs(stick(r, right * 2 + 1)) < IW_REST;
}

static void modern_report(int pad, uint8_t *r)
{
    /* Per pad: when each shoulder went down (0: up), and whether this press
     * turned out to be napalm (both shoulders). */
    static DWORD since[4][2];
    static int napalm[4];
    DWORD now = GetTickCount();
    int lb = r[R_WHITE] > 30, rb = r[R_BLACK] > 30, s, both;

    if (pad < 0 || pad > 3)
        return;

    /* The shoulders are ours now; Back and D-pad down take their old jobs
     * (and still do theirs in the menus, where White and Black do nothing). */
    r[R_WHITE] = (r[R_DIG] & D_BACK) ? 0xFF : 0;
    r[R_BLACK] = (r[R_DIG] & D_DOWN) ? 0xFF : 0;

    for (s = 0; s < 2; s++) {
        int held = s ? rb : lb;
        if (!held)
            since[pad][s] = 0;
        else if (!since[pad][s])
            since[pad][s] = now ? now : 1;
    }
    if (!lb && !rb)
        napalm[pad] = 0;
    both = lb && rb && (since[pad][0] > since[pad][1] ? since[pad][0] - since[pad][1]
                                                       : since[pad][1] - since[pad][0]) <= IW_CLICK_DELAY_MS;
    if (both)
        napalm[pad] = 1;
    if (napalm[pad]) {
        /* Both clicks, the sticks left as they are. */
        if (lb && rb)
            r[R_DIG] |= D_LCLICK | D_RCLICK;
        return;
    }

    for (s = 0; s < 2; s++) {
        int held = s ? rb : lb;
        if (!held)
            continue;
        if (at_rest(r, s)) {
            /* Dash forward; turn around (the right stick pulled back). */
            set_stick(r, s * 2, 0);
            set_stick(r, s * 2 + 1, s ? (int16_t)-32767 : (int16_t)32767);
        }
        if (now - since[pad][s] >= IW_CLICK_DELAY_MS)
            r[R_DIG] |= s ? D_RCLICK : D_LCLICK;
    }
}

static void report_hook(int pad, uint8_t *r)
{
    /* First, so Modern's injected pushes below keep the game's own sense. */
    if (s_look == IW_LOOK_STANDARD) {
        int16_t v = stick(r, 3);
        set_stick(r, 3, v == -32768 ? (int16_t)32767 : (int16_t)-v);
    }
    if (s_scheme == IW_MODERN)
        modern_report(pad, r);
}

/* ---- the keyboard ------------------------------------------------------- */

static void bind(InputBindings *b, int control, int vk)
{
    if (b->count[control] < INPUT_BINDINGS_PER_CONTROL)
        b->key[control][b->count[control]++] = (uint8_t)vk;
}

static void keys_hook(InputBindings *b)
{
    if (s_scheme != IW_MODERN)
        return;
    memset(b->count, 0, sizeof b->count);
    b->diagonal = INPUT_DIAGONAL_ROUND;
    bind(b, INPUT_LSTICK_UP, 'W');
    bind(b, INPUT_LSTICK_DOWN, 'S');
    bind(b, INPUT_LSTICK_LEFT, 'A');
    bind(b, INPUT_LSTICK_RIGHT, 'D');
    bind(b, INPUT_RSTICK_UP, VK_UP);
    bind(b, INPUT_RSTICK_DOWN, VK_DOWN);
    bind(b, INPUT_RSTICK_LEFT, VK_LEFT);
    bind(b, INPUT_RSTICK_RIGHT, VK_RIGHT);
    bind(b, INPUT_LEFT_TRIGGER, VK_SPACE);
    bind(b, INPUT_RIGHT_TRIGGER, VK_RCONTROL);
    bind(b, INPUT_WHITE, VK_SHIFT);          /* LB: dash */
    bind(b, INPUT_WHITE, VK_LSHIFT);
    bind(b, INPUT_WHITE, 'F');               /* both: napalm */
    bind(b, INPUT_BLACK, 'Q');               /* RB: quick turn */
    bind(b, INPUT_BLACK, 'F');
    bind(b, INPUT_A, '1');
    bind(b, INPUT_B, '2');
    bind(b, INPUT_X, '3');
    bind(b, INPUT_Y, '4');
    bind(b, INPUT_BACK, VK_TAB);             /* the map */
    bind(b, INPUT_BACK, VK_BACK);
    bind(b, INPUT_DPAD_DOWN, 'T');           /* the timer */
    bind(b, INPUT_START, VK_RETURN);
    bind(b, INPUT_START, VK_ESCAPE);
}

/* ---- the mouse ---------------------------------------------------------- */

static void mouse_apply(void)
{
    int modern = s_scheme == IW_MODERN;
    if (!s_mouse) {
        mkb_set_enabled(0);
        return;
    }
    mkb_configure("keys", "0");              /* the key map has the keys */
    mkb_configure("btn_left", "rt");
    mkb_configure("btn_right", modern ? "black" : "lt");   /* quick turn : jump */
    mkb_configure("btn_middle", "none");
    mkb_configure("btn_x1", modern ? "white" : "none");    /* dash */
    mkb_configure("btn_x2", "none");
    mkb_configure("wheel", "none");
    mkb_set_enabled(1);
}

/* ---- the menu ----------------------------------------------------------- */

static int scheme_get(void) { return s_scheme; }

static void scheme_set(int v)
{
    s_scheme = v == IW_ORIGINAL ? IW_ORIGINAL : IW_MODERN;
    mouse_apply();
}

static int mouse_get(void) { return s_mouse; }

static void mouse_set(int v)
{
    s_mouse = v != 0;
    mouse_apply();
}

static const char *const s_names[] = { "Original", "Modern" };
static const char *const s_values[] = { "original", "modern" };

static const FbGameChoice s_choice = {
    "Control scheme", "Layout",
    "Modern puts boost dash on LB, quick turn on RB and GV Napalm on both, with the map "
    "on Back and the timer on D-pad down. Original is the 2002 layout, where those "
    "moves are stick clicks.",
    "input", "controls", "IW_CONTROLS",
    2, s_names, s_values, IW_MODERN, scheme_get, scheme_set
};

static int look_get(void) { return s_look; }
static void look_set(int v) { s_look = v == IW_LOOK_FLIGHT ? IW_LOOK_FLIGHT : IW_LOOK_STANDARD; }

static const char *const s_look_names[] = { "Flight", "Standard" };
static const char *const s_look_values[] = { "flight", "standard" };

static const FbGameChoice s_look_choice = {
    "Look up/down", "Layout",
    "Standard: push the right stick up (or the mouse forward) to look up. Flight is the "
    "game's own, like a flight stick: push up to look down.",
    "input", "look", "IW_LOOK",
    2, s_look_names, s_look_values, IW_LOOK_STANDARD, look_get, look_set
};

static const char *const s_onoff[] = { "Off", "On" };
static const char *const s_onoff_ini[] = { "0", "1" };

static const FbGameChoice s_mouse_choice = {
    "Mouse aim", "Layout",
    "Aims with the mouse and fires with a click, hiding the pointer while the game has "
    "the focus. F9 lets go of it; this menu always gives it back.",
    "input", "mouse_aim", "IW_MOUSE_AIM",
    2, s_onoff, s_onoff_ini, 0, mouse_get, mouse_set
};

static volatile int s_onscreen = 1;
static int onscreen_get(void) { return s_onscreen; }
static void onscreen_set(int v) { s_onscreen = v != 0; }

static const FbGameChoice s_onscreen_choice = {
    "Controls on screen", "Layout",
    "In a mission, the controls in use beside the picture when the window leaves room "
    "either side of it, or a small card in its top-left corner for the first 20 seconds "
    "when it doesn't.",
    "input", "onscreen", "IW_ONSCREEN",
    2, s_onoff, s_onoff_ini, 1, onscreen_get, onscreen_set
};

static const FbControlsCard s_card_modern = {
    "Modern controls",
    {
        [UI_PAD_LT]     = "Jump, again in the air to boost",
        [UI_PAD_LB]     = "Boost dash",
        [UI_PAD_BACK]   = "Map",
        [UI_PAD_LSTICK] = "Move",
        [UI_PAD_DPAD]   = "Down: mission timer",
        [UI_PAD_RT]     = "Fire",
        [UI_PAD_RB]     = "Quick turn",
        [UI_PAD_START]  = "Pause",
        [UI_PAD_FACE]   = "Pick a weapon",
        [UI_PAD_RSTICK] = "Aim and turn",
    },
    "LB + RB: GV Napalm. With its stick at rest, dash goes forward and quick turn turns around.\n"
    "Keyboard: WASD move, arrows aim, Space jump, Right Ctrl fire, Shift dash, Q turn, F napalm, "
    "1-4 weapons, Tab map, Enter pause. Mouse aim on: click fire, right click turn."
};

static const FbControlsCard s_card_original = {
    "Original controls",
    {
        [UI_PAD_LT]     = "Jump, again in the air to boost",
        [UI_PAD_LB]     = "Map",
        [UI_PAD_BACK]   = NULL,
        [UI_PAD_LSTICK] = "Move; push and click: dash",
        [UI_PAD_DPAD]   = NULL,
        [UI_PAD_RT]     = "Fire",
        [UI_PAD_RB]     = "Mission timer",
        [UI_PAD_START]  = "Pause",
        [UI_PAD_FACE]   = "Pick a weapon",
        [UI_PAD_RSTICK] = "Aim; push and click: turn",
    },
    "Click both sticks: GV Napalm.\n"
    "Keyboard: WASD move, IJKL aim, Shift and Ctrl the stick clicks, Z X C V = A B X Y, "
    "1 and 3 the triggers, Q and E = LB and RB, Enter pause. Mouse aim on: click fire, right click jump."
};

static const FbControlsCard *card(void)
{
    return s_scheme == IW_MODERN ? &s_card_modern : &s_card_original;
}

const struct FbControlsCard *iw_controls_card(void) { return card(); }
int iw_controls_modern(void) { return s_scheme == IW_MODERN; }
int iw_controls_onscreen(void) { return s_onscreen; }

void iw_controls_init(void)
{
    g_xbox_pad_report_hook = report_hook;
    g_xbox_keyboard_bindings_hook = keys_hook;
    xbox_FbAddChoice(&s_choice);
    xbox_FbAddChoice(&s_look_choice);
    xbox_FbAddChoice(&s_mouse_choice);
    xbox_FbAddChoice(&s_onscreen_choice);
    xbox_FbSetControlsCard(card, "Controls reference",
                           "The chosen control scheme on a controller, with the keyboard and mouse under it.");
}
