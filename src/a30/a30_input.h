#ifndef A30_INPUT_H
#define A30_INPUT_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

void A30_InputInit(void);
void A30_InputHandleEvent(const SDL_Event *ev);
void A30_InputReset(void);
const Uint8 *A30_GetKeyboardState(void);

/* The scancode an A30 key event maps to (used by the number-pad overlay). */
SDL_Scancode A30_InputEventScancode(const SDL_Event *ev);

/* Human-readable name for a bound A30 button (A, B, X, Y, L1, L2, ...). */
const char *A30_ButtonName(int scancode);

/* 1 for the MENU/HOME button's key-down; used to exit the game. */
int A30_InputEventIsHome(const SDL_Event *ev);

#ifdef __cplusplus
}
#endif

#endif /* A30_INPUT_H */
