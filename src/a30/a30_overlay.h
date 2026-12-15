#ifndef A30_OVERLAY_H
#define A30_OVERLAY_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Number-pad overlay.  Opened by the bound number-pad key (L2/E by default);
 * while open it consumes the pad and injects the selected digit through
 * DoomCanvas_keyPressed. */
void A30_OverlayOpen(void);
void A30_OverlayClose(void);
int A30_OverlayIsOpen(void);

/* 1 when this event is the configured number-pad key-down. */
int A30_OverlayShouldOpen(const SDL_Event *ev);

/* Consume a key event while the pad is open. */
void A30_OverlayHandleEvent(const SDL_Event *ev);

/* Draw the pad on top of the current game frame. */
void A30_OverlayDraw(void);

#ifdef __cplusplus
}
#endif

#endif /* A30_OVERLAY_H */
