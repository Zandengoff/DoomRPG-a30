/* a30_overlay.c -- the shoulder-button number pad for code/password entry.
 *
 * The A30 has no number keys, but Doom RPG uses numeric codes (cheats, keypad
 * puzzles and passwords).  The number-pad button (L2 by default, E on the
 * device) opens this modal pad; A types the selected digit through the game's
 * normal key path, and B/START/L2 closes it.
 *
 * The pad deliberately uses the game's own 13x17 menu font (the same one the
 * in-game menus use at 320x240), the same black/dark-blue grid backdrop and
 * the same hand cursor, so it looks like another Doom RPG menu.
 */
#include "a30_overlay.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

#include "../DoomRPG.h"
#include "../DoomCanvas.h"
#include "../MenuSystem.h"
#include "a30_input.h"

extern DoomRPG_t *doomRpg;

#define GRID_COLS 5
#define GRID_ROWS 2
#define CELL_W 24
#define CELL_H 22
#define CELL_GAP 4

static int sOpen;
static int sRow;
static int sCol;
static char sHistory[24];

static const char sDigits[GRID_ROWS][GRID_COLS] = {
    { '1', '2', '3', '4', '5' },
    { '6', '7', '8', '9', '0' }
};

static int selected_digit(void)
{
    if (sRow == 0) {
        return sCol + 1;            /* 1..5 */
    }
    if (sCol == GRID_COLS - 1) {
        return 0;                   /* 0 */
    }
    return sCol + 6;                /* 6..9 */
}

static void type_digit(void)
{
    int digit = selected_digit();
    size_t len = strlen(sHistory);

    if (doomRpg != NULL && doomRpg->doomCanvas != NULL) {
        DoomCanvas_keyPressed(doomRpg->doomCanvas, AVK_0 + digit);
    }
    if (len >= sizeof(sHistory) - 1) {
        memmove(sHistory, sHistory + 1, sizeof(sHistory) - 2);
        len = sizeof(sHistory) - 2;
    }
    sHistory[len] = (char)('0' + digit);
    sHistory[len + 1] = '\0';
}

void A30_OverlayOpen(void)
{
    sOpen = 1;
    sRow = 0;
    sCol = 0;
    sHistory[0] = '\0';
}

void A30_OverlayClose(void)
{
    sOpen = 0;
}

int A30_OverlayIsOpen(void)
{
    return sOpen;
}

int A30_OverlayShouldOpen(const SDL_Event *ev)
{
    SDL_Scancode sc;
    int i;

    if (ev == NULL || ev->type != SDL_KEYDOWN || ev->key.repeat) {
        return 0;
    }

    sc = A30_InputEventScancode(ev);
    if (sc == SDL_SCANCODE_UNKNOWN) {
        return 0;
    }

    for (i = 0; i < KEYBINDS_MAX; i++) {
        int bind = keyMapping[KEYBIND_NUMPAD].keyBinds[i];

        if (bind >= 0 &&
            !(bind & (IS_CONTROLLER_BUTTON | IS_MOUSE_BUTTON)) &&
            bind == (int)sc) {
            return 1;
        }
    }
    return 0;
}

void A30_OverlayHandleEvent(const SDL_Event *ev)
{
    SDL_Scancode sc;

    if (!sOpen || ev == NULL || ev->type != SDL_KEYDOWN || ev->key.repeat) {
        return;
    }

    sc = A30_InputEventScancode(ev);
    switch (sc) {
    case SDL_SCANCODE_UP:
        if (sRow > 0) sRow--;
        break;
    case SDL_SCANCODE_DOWN:
        if (sRow < GRID_ROWS - 1) sRow++;
        break;
    case SDL_SCANCODE_LEFT:
        if (sCol > 0) sCol--;
        else sCol = GRID_COLS - 1;
        break;
    case SDL_SCANCODE_RIGHT:
        if (sCol < GRID_COLS - 1) sCol++;
        else sCol = 0;
        break;
    case SDL_SCANCODE_SPACE:
        type_digit();
        break;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_E:       /* L2 closes as well */
        sOpen = 0;
        break;
    default:
        break;
    }
}

void A30_OverlayDraw(void)
{
    DoomRPG_t *rpg;
    DoomCanvas_t *canvas;
    int dw, dh;
    int x0, y0;
    int row, col;
    char title[] = "Number Pad";
    char hint[] = "D-PAD SELECT   A TYPE   B/START/L2 CLOSE";
    char line[48];
    const char *history;
    size_t history_len;
    int savedFontColor;

    if (!sOpen || doomRpg == NULL || doomRpg->doomCanvas == NULL) {
        return;
    }
    rpg = doomRpg;
    canvas = rpg->doomCanvas;
    if (canvas->imgLargerFont.imgBitmap == NULL || canvas->imgFont.imgBitmap == NULL) {
        return;
    }

    savedFontColor = canvas->fontColor;

    dw = canvas->displayRect.w;
    dh = canvas->displayRect.h;
    if (dw <= 0 || dh <= 0) {
        return;
    }

    DoomRPG_setClipFalse(rpg);

    /* Same black + dark-blue grid backdrop as the in-game menus. */
    DoomRPG_setColor(rpg, 0x000000);
    DoomRPG_fillRect(rpg, 0, 0, dw, dh);
    DoomRPG_setColor(rpg, 0x050A4A);
    for (x0 = 0; x0 < dw; x0 += 8) {
        DoomRPG_drawLine(rpg, x0, 0, x0, dh - 1);
    }
    for (y0 = 0; y0 < dh; y0 += 8) {
        DoomRPG_drawLine(rpg, 0, y0, dw - 1, y0);
    }

    /* Title in the game's larger menu font. */
    DoomRPG_setFontColor(rpg, 0xffffffff);
    DoomCanvas_drawFont(canvas, title, 4, 4, 0, 0, -1, 1);

    x0 = (dw - (GRID_COLS * CELL_W + (GRID_COLS - 1) * CELL_GAP)) / 2;
    y0 = (dh - (GRID_ROWS * CELL_H + (GRID_ROWS - 1) * CELL_GAP)) / 2;

    for (row = 0; row < GRID_ROWS; row++) {
        for (col = 0; col < GRID_COLS; col++) {
            int x = x0 + col * (CELL_W + CELL_GAP);
            int y = y0 + row * (CELL_H + CELL_GAP);
            int selected = (row == sRow && col == sCol);
            char digit[2];

            DoomRPG_setColor(rpg, selected ? 0x1A2440 : 0x101418);
            DoomRPG_fillRect(rpg, x, y, CELL_W, CELL_H);
            DoomRPG_setColor(rpg, selected ? 0xFFFFFF : 0x505860);
            DoomRPG_drawRect(rpg, x, y, CELL_W - 1, CELL_H - 1);

            if (selected) {
                DoomCanvas_drawImage(canvas, &rpg->menuSystem->imgHand,
                                     x - 2, y + CELL_H / 2, 40);
                DoomRPG_setFontColor(rpg, 0xFF80C0FF);
            }
            else {
                DoomRPG_setFontColor(rpg, 0xffffffff);
            }

            digit[0] = sDigits[row][col];
            digit[1] = '\0';
            DoomCanvas_drawFont(canvas, digit,
                                x + (CELL_W - 13) / 2,
                                y + (CELL_H - 17) / 2,
                                0, 0, -1, 1);
        }
    }

    history = sHistory;
    history_len = strlen(history);
    if (history_len > 12) {
        history += history_len - 12;
    }
    snprintf(line, sizeof(line), "Typed: %s", history_len ? history : "-");
    DoomRPG_setFontColor(rpg, 0xffffffff);
    DoomCanvas_drawFont(canvas, line, 4, dh - 40, 0, 0, -1, 1);

    DoomRPG_setFontColor(rpg, 0x808080);
    DoomCanvas_drawFont(canvas, hint, 4, dh - 18, 0, 0, -1, 0);

    /* The HUD relies on the canvas font colour staying white; do not let the
     * grey hint colour leak into the next gameplay frame. */
    DoomRPG_setFontColor(rpg, savedFontColor);
}
