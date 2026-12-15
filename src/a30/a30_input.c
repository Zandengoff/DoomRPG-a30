/* a30_input.c -- the A30's pad as a keyboard state.
 *
 * The Miyoo A30's built-in SDL2 ("mali") reports the pad as SDL keyboard
 * events (D-pad = arrows, A = Space, B = LCTRL, ...), not as a joystick.  The
 * desktop game already reads SDL_GetKeyboardState(), so we keep our own
 * scancode array fed from those events and hand it to the game.  This also
 * keeps the in-game key-remap menu working unchanged.
 */
#include "a30_input.h"
#include "a30_platform.h"

static Uint8 sState[SDL_NUM_SCANCODES];

static SDL_Scancode map_sym(SDL_Keycode sym, SDL_Scancode scancode);

void A30_InputInit(void)
{
    SDL_memset(sState, 0, sizeof(sState));
}

void A30_InputReset(void)
{
    SDL_memset(sState, 0, sizeof(sState));
}

SDL_Scancode A30_InputEventScancode(const SDL_Event *ev)
{
    if (ev == NULL || (ev->type != SDL_KEYDOWN && ev->type != SDL_KEYUP)) {
        return SDL_SCANCODE_UNKNOWN;
    }
    return map_sym(ev->key.keysym.sym, ev->key.keysym.scancode);
}

int A30_InputEventIsHome(const SDL_Event *ev)
{
    if (ev == NULL || ev->type != SDL_KEYDOWN || ev->key.repeat) {
        return 0;
    }
    switch (ev->key.keysym.sym) {
    case SDLK_ESCAPE:
    case SDLK_AC_BACK:
    case SDLK_HOME:
    case SDLK_MENU:
        return 1;
    default:
        return 0;
    }
}

static SDL_Scancode map_sym(SDL_Keycode sym, SDL_Scancode scancode)
{
    /* The A30 MENU button has appeared as Escape and as the Android-style
     * back/home keys depending on the SDL build.  Treat all of them as the
     * game's menu key. */
    switch (sym) {
    case SDLK_ESCAPE:
    case SDLK_AC_BACK:
    case SDLK_HOME:
        return SDL_SCANCODE_ESCAPE;
    default:
        break;
    }

    /* Prefer the symbol: the A30's mali SDL2 synthesizes these key events and
     * has been observed to fill scancode inconsistently. */
    {
        SDL_Scancode mapped = SDL_GetScancodeFromKey(sym);
        if (mapped != SDL_SCANCODE_UNKNOWN && mapped < SDL_NUM_SCANCODES) {
            return mapped;
        }
    }
    if (scancode != SDL_SCANCODE_UNKNOWN && scancode < SDL_NUM_SCANCODES) {
        return scancode;
    }
    return SDL_SCANCODE_UNKNOWN;
}

void A30_InputHandleEvent(const SDL_Event *ev)
{
    SDL_Scancode sc;

    if (ev == NULL) {
        return;
    }
    if (ev->type != SDL_KEYDOWN && ev->type != SDL_KEYUP) {
        return;
    }

    sc = map_sym(ev->key.keysym.sym, ev->key.keysym.scancode);
    if (sc == SDL_SCANCODE_UNKNOWN) {
        return;
    }

    if (ev->type == SDL_KEYDOWN) {
        /* SDL sends repeat events; the state is already down. */
        sState[sc] = 1;
    } else {
        sState[sc] = 0;
    }
}

const Uint8 *A30_GetKeyboardState(void)
{
    return sState;
}

const char *A30_ButtonName(int scancode)
{
    switch ((SDL_Scancode)scancode) {
    case SDL_SCANCODE_UP:        return "D-UP";
    case SDL_SCANCODE_DOWN:      return "D-DOWN";
    case SDL_SCANCODE_LEFT:      return "D-LEFT";
    case SDL_SCANCODE_RIGHT:     return "D-RIGHT";
    case SDL_SCANCODE_SPACE:     return "A";
    case SDL_SCANCODE_LCTRL:     return "B";
    case SDL_SCANCODE_LSHIFT:    return "X";
    case SDL_SCANCODE_LALT:      return "Y";
    case SDL_SCANCODE_E:         return "L2";
    case SDL_SCANCODE_TAB:       return "L1";
    case SDL_SCANCODE_T:         return "R2";
    case SDL_SCANCODE_BACKSPACE: return "R1";
    case SDL_SCANCODE_RETURN:    return "START";
    case SDL_SCANCODE_RCTRL:     return "SELECT";
    case SDL_SCANCODE_ESCAPE:    return "MENU";
    case SDL_SCANCODE_HOME:      return "HOME";
    default:
        {
            const char *name = SDL_GetScancodeName((SDL_Scancode)scancode);
            return (name != NULL && name[0] != '\0') ? name : "?";
        }
    }
}
