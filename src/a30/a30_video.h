#ifndef A30_VIDEO_H
#define A30_VIDEO_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Create the 480x640 panel window, the accelerated presenter and the 320x240
 * software surface the game draws into.  Returns 1 on success. */
int A30_VideoInit(void);
void A30_VideoShutdown(void);
int A30_VideoReady(void);

/* The renderer that targets the 320x240 game surface (for overlays). */
SDL_Renderer *A30_GetGameRenderer(void);

/* Rotate/scale the game's 320x240 surface onto the A30 panel and present it. */
void A30_Present(void);

/* Draw a simple error screen, present it and wait briefly for a button.  Safe
 * to call before the video is ready (it only logs then). */
void A30_ShowError(const char *title, const char *message);

#ifdef __cplusplus
}
#endif

#endif /* A30_VIDEO_H */
