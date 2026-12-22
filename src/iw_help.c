/*
 * The controls on screen: in a mission, the controls of the scheme in use
 * (iw_controls.c's reference card) beside the picture when the window leaves
 * bars either side of it (a 4:3 picture in a wider window), else a small
 * card in the picture's top-left corner, hidden while the game is paused.
 * Settings > Controls > Controls on screen ([input] onscreen) turns it off.
 *
 * Painted with GDI into the window's layer (g_xbox_fb_layer_hook,
 * fb_present.c), on the presenting thread, only when what it shows changes.
 * Ported from Titanium Legion's sb_help.c.
 */
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fb_game.h"                /* xboxrecomp src/video: FbControlsCard */
#include "fb_ui.h"                  /* UI_PAD_* */

#include "iw_controls.h"

void xbox_FramebufferPictureRect(int cw, int ch, int *x, int *y, int *w, int *h);
ptrdiff_t xbox_GetMemoryOffset(void);

extern int (*g_xbox_fb_layer_hook)(HDC dc, uint32_t *bits, int w, int h);

/* The game's state, found by comparing memory snapshots (2026-12-21):
 * 0x26654C is 0 on the title and in the attract demos, 3 in the lab's menus
 * and the briefing, and 2 in a mission (paused too). 0x229744 is 0 while a
 * mission is held (the pause menu; the tutorial radio too, it seems), 1
 * while it plays. */
#define IW_GAME_MODE     0x0026654Cu
#define IW_MODE_MISSION  2
#define IW_RUNNING       0x00229744u

static uint32_t guest_u32(uint32_t addr)
{
    uint32_t v;
    memcpy(&v, (const void *)(xbox_GetMemoryOffset() + (ptrdiff_t)addr), 4);
    return v;
}

#define INK      RGB(222, 236, 240)
#define DIM      RGB(140, 160, 168)
#define ACCENT   RGB(0x37, 0xC8, 0xDC)  /* IronWing's theme */
#define CHIP     RGB(44, 60, 68)
#define BG       0x080C0Eu              /* 0xRRGGBB in the DIB's BGRA order */

static void fill_alpha(uint32_t *bits, int w, int h, const RECT *r, uint32_t rgb, unsigned a)
{
    int x, y;
    for (y = r->top < 0 ? 0 : r->top; y < r->bottom && y < h; y++)
        for (x = r->left < 0 ? 0 : r->left; x < r->right && x < w; x++)
            bits[(size_t)y * w + x] = rgb | (a << 24);
}

/* GDI text clears alpha: give back the box's opacity. */
static void seal_alpha(uint32_t *bits, int w, int h, const RECT *r, unsigned a)
{
    int x, y;
    GdiFlush();
    for (y = r->top < 0 ? 0 : r->top; y < r->bottom && y < h; y++)
        for (x = r->left < 0 ? 0 : r->left; x < r->right && x < w; x++)
            bits[(size_t)y * w + x] = (bits[(size_t)y * w + x] & 0xFFFFFFu) | (a << 24);
}

static HFONT font(int px, int bold)
{
    return CreateFontA(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

static void text(HDC dc, const char *s, int x, int y, int w, int h, UINT fmt, COLORREF c)
{
    RECT r;
    SetRect(&r, x, y, x + w, y + h);
    SetTextColor(dc, c);
    DrawTextA(dc, s, -1, &r, fmt | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
}

/* Each side of the pad in its own bar: the button and what it does now. */
typedef struct { int part; const char *chip; COLORREF fill; } Part;

static const Part s_left_parts[] = {
    {UI_PAD_LT, "LT", CHIP}, {UI_PAD_LB, "LB", CHIP}, {UI_PAD_LSTICK, "L stick", CHIP},
    {UI_PAD_DPAD, "D-pad", CHIP}, {UI_PAD_BACK, "Back", CHIP},
};
static const Part s_right_parts[] = {
    {UI_PAD_RT, "RT", CHIP}, {UI_PAD_RB, "RB", CHIP}, {UI_PAD_RSTICK, "R stick", CHIP},
    {UI_PAD_FACE, "ABXY", CHIP}, {UI_PAD_START, "Start", CHIP},
};

/* A button: a pill with its name. */
static void chip(HDC dc, const Part *p, int x, int y, int w, int h)
{
    HBRUSH br = CreateSolidBrush(p->fill), ob;
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(70, 120, 132)), op;
    ob = (HBRUSH)SelectObject(dc, br);
    op = (HPEN)SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, h, h);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(br);
    DeleteObject(pen);
    text(dc, p->chip, x, y, w, h, DT_CENTER, INK);
}

/* Text wrapped into a box, centred on `mid`; returns its height. */
static int wrapped(HDC dc, const char *s, int x, int mid, int w, COLORREF c, int draw)
{
    RECT r;
    SetRect(&r, x, 0, x + w, 0);
    DrawTextA(dc, s, -1, &r, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
    if (draw) {
        int hgt = r.bottom;
        SetRect(&r, x, mid - hgt / 2, x + w, mid - hgt / 2 + hgt);
        SetTextColor(dc, c);
        DrawTextA(dc, s, -1, &r, DT_WORDBREAK | DT_NOPREFIX);
    }
    return r.bottom;
}

/* One bar: its heading, its side's buttons, then one line of the card's
 * notes. Each row is as tall as its label wraps to; returns the height. */
static int side_layout(HDC dc, const FbControlsCard *card, int bw, int px, const Part *parts, int n,
                       const char *notes, int draw, int x0, int y0, const char *heading)
{
    int m = bw / 12, row = px * 3, chh = px * 3 / 2, chw = px * 4, gap = m / 2 + px / 3;
    int lw = bw - 2 * m - chw - gap, y = y0, i;
    HFONT plain = font(px, 0), bold = font(px, 1), note_font = font(px * 5 / 6, 0);
    HFONT old = (HFONT)SelectObject(dc, bold);

    if (draw)
        text(dc, heading, x0 + m, y, bw - 2 * m, row, DT_LEFT, ACCENT);
    y += row + px / 2;
    for (i = 0; i < n; i++) {
        const char *label = card->label[parts[i].part];
        int lh, rh;
        if (!label)
            continue;
        SelectObject(dc, plain);
        lh = wrapped(dc, label, 0, 0, lw, INK, 0);
        rh = lh + px > row ? lh + px : row;
        if (draw) {
            SelectObject(dc, bold);
            chip(dc, &parts[i], x0 + m, y + (rh - chh) / 2, chw, chh);
            SelectObject(dc, plain);
            wrapped(dc, label, x0 + m + chw + gap, y + rh / 2, lw, INK, 1);
        }
        y += rh;
    }
    if (notes && *notes) {
        int nh;
        SelectObject(dc, note_font);
        y += px;
        nh = wrapped(dc, notes, 0, 0, bw - 2 * m, DIM, 0);
        if (draw)
            wrapped(dc, notes, x0 + m, y + nh / 2, bw - 2 * m, DIM, 1);
        y += nh;
    }
    SelectObject(dc, old);
    DeleteObject(plain);
    DeleteObject(bold);
    DeleteObject(note_font);
    return y - y0;
}

static void paint_side(HDC dc, uint32_t *bits, int w, int h, int x0, int bw, const FbControlsCard *card,
                       const Part *parts, int n, const char *heading, const char *notes)
{
    int px = h / 44, top = h / 10;
    RECT bar;

    if (px > bw / 13) px = bw / 13;
    while (px > 9 && top + side_layout(dc, card, bw, px, parts, n, notes, 0, 0, 0, heading) > h - h / 20)
        px--;
    if (px < 9) px = 9;
    SetRect(&bar, x0, 0, x0 + bw, h);
    fill_alpha(bits, w, h, &bar, BG, 0xF0);
    SetBkMode(dc, TRANSPARENT);
    side_layout(dc, card, bw, px, parts, n, notes, 1, x0, top, heading);
    seal_alpha(bits, w, h, &bar, 0xF0);
}

/* Without room beside the picture: the moves a fight needs, small, in the
 * picture's top-left corner (GunValkyrie's HUD keeps to the other corners). */
static void paint_corner(HDC dc, uint32_t *bits, int w, int h, int px0, int py0, int pw,
                         const FbControlsCard *card)
{
    static const Part parts[] = {
        {UI_PAD_RT, "RT", CHIP}, {UI_PAD_LT, "LT", CHIP}, {UI_PAD_LB, "LB", CHIP},
        {UI_PAD_RB, "RB", CHIP}, {UI_PAD_RSTICK, "R stick", CHIP}, {UI_PAD_START, "Start", CHIP},
    };
    int px = h / 60, row, chw, chh, bw, i, n = 0, y;
    HFONT plain, bold, old;
    RECT box;

    if (px < 10) px = 10;
    row = px * 2;
    chh = px * 3 / 2;
    chw = px * 4;
    bw = pw / 4 < px * 18 ? px * 18 : pw / 4;
    for (i = 0; i < (int)(sizeof parts / sizeof parts[0]); i++)
        n += card->label[parts[i].part] != NULL;
    SetRect(&box, px0 + px, py0 + px, px0 + px + bw, py0 + px + row * (n + 1) + px);
    fill_alpha(bits, w, h, &box, BG, 0xB8);
    plain = font(px, 0);
    bold = font(px, 1);
    SetBkMode(dc, TRANSPARENT);
    old = (HFONT)SelectObject(dc, bold);
    y = box.top + px / 2;
    for (i = 0; i < (int)(sizeof parts / sizeof parts[0]); i++) {
        const char *label = card->label[parts[i].part];
        if (!label)
            continue;
        SelectObject(dc, bold);
        chip(dc, &parts[i], box.left + px / 2, y + (row - chh) / 2, chw, chh);
        SelectObject(dc, plain);
        text(dc, label, box.left + px / 2 + chw + px / 2, y, bw - chw - px * 3 / 2, row,
             DT_LEFT | DT_END_ELLIPSIS, INK);
        y += row;
    }
    text(dc, "Every control: F10, Controls reference", box.left + px / 2, y, bw - px, row,
         DT_LEFT | DT_END_ELLIPSIS, DIM);
    SelectObject(dc, old);
    DeleteObject(plain);
    DeleteObject(bold);
    seal_alpha(bits, w, h, &box, 0xB8);
}

/* Whether the mission is playing, held steady. 0x229744 also drops to 0 for
 * a moment during play (radio calls, scene changes: the user saw the corner
 * card "popping on and off", 2026-12-22; drops of 0.75-3 s came 25 times in
 * 16 minutes of play with no pause), so the card only hides once the
 * flag has read 0 for IW_HIDE_MS, and shows again at once. IW_HELP_TRACE=1
 * prints each change of the raw flag. */
#define IW_HIDE_MS 3000
static int mission_running(void)
{
    static int last_raw = -1, trace = -1;
    static DWORD zero_since;
    int raw = guest_u32(IW_RUNNING) != 0;
    DWORD now = GetTickCount();

    if (trace < 0)
        trace = getenv("IW_HELP_TRACE") && *getenv("IW_HELP_TRACE") != '0';
    if (trace && raw != last_raw)
        fprintf(stderr, "[HELP] running flag %d at %lu ms\n", raw, (unsigned long)now);
    last_raw = raw;
    if (raw) {
        zero_since = 0;
        return 1;
    }
    if (!zero_since)
        zero_since = now ? now : 1;
    return now - zero_since < IW_HIDE_MS;
}

static int layer(HDC dc, uint32_t *bits, int w, int h)
{
    static int last_mode = -1, last_w, last_h, last_px, last_pw;
    static const FbControlsCard *last_card;
    const FbControlsCard *card = iw_controls_card();
    int px, py, pw, ph, mode = 0;

    xbox_FramebufferPictureRect(w, h, &px, &py, &pw, &ph);
    if (card && iw_controls_onscreen() && guest_u32(IW_GAME_MODE) == IW_MODE_MISSION) {
        if (px >= 150 && px * 100 >= w * 7)
            mode = 1;                       /* beside the picture */
        else if (mission_running())
            mode = 2;                       /* in its corner, not over the pause menu */
    }
    if (!mode) {
        last_mode = 0;
        return 0;
    }
    if (mode == last_mode && card == last_card && w == last_w && h == last_h
        && px == last_px && pw == last_pw)
        return 1;
    last_mode = mode;
    last_card = card;
    last_w = w;
    last_h = h;
    last_px = px;
    last_pw = pw;
    memset(bits, 0, (size_t)w * h * 4);
    if (mode == 1) {
        char left[512] = "", right[512] = "";
        const char *nl = card->notes ? strchr(card->notes, '\n') : NULL;
        if (card->notes) {                  /* line 1 on the right, line 2 on the left */
            snprintf(right, sizeof right, "%.*s",
                     nl ? (int)(nl - card->notes) : (int)strlen(card->notes), card->notes);
            if (nl)
                snprintf(left, sizeof left, "%s", nl + 1);
        }
        paint_side(dc, bits, w, h, 0, px, card, s_left_parts,
                   (int)(sizeof s_left_parts / sizeof s_left_parts[0]),
                   iw_controls_modern() ? "MODERN" : "ORIGINAL", left);
        paint_side(dc, bits, w, h, px + pw, w - px - pw, card, s_right_parts,
                   (int)(sizeof s_right_parts / sizeof s_right_parts[0]), "CONTROLS", right);
    } else {
        paint_corner(dc, bits, w, h, px < 0 ? 0 : px, py < 0 ? 0 : py, pw > w ? w : pw, card);
    }
    return 2;
}

void iw_help_init(void)
{
    g_xbox_fb_layer_hook = layer;
}
