/* a30_video.c -- the Miyoo A30 screen for the DoomRPG PC port.
 *
 * The A30's panel is 480x640 portrait.  Its built-in SDL2 ("mali" video
 * driver) presents through GLES, so this file owns the window, an accelerated
 * renderer and one streaming RGB565 texture.  The game itself keeps drawing
 * with the SDL2 renderer API into a 320x240 ARGB8888 surface; every present we
 * turn that picture 2x onto the portrait panel (-90 degrees).  This is the
 * same present arrangement the finished Perfect Dark A30 port uses.
 */
#include "a30_video.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../DoomRPG.h"
#include "../DoomCanvas.h"
#include "../SDL_Video.h"
#include "a30_font.h"
#include "a30_platform.h"

extern DoomRPG_t *doomRpg;

#define PANEL_W 480
#define PANEL_H 640
#define GAME_W  320
#define GAME_H  240

static SDL_Window *sWin;
static SDL_Renderer *sRen;          /* accelerated presenter */
static SDL_Texture *sTex;           /* panel-sized RGB565 streaming texture */
static uint16_t *sRot;              /* panel-sized RGB565 picture */
static SDL_Texture *sTexSrc;        /* source-sized texture for bilinear */
static uint16_t *sRotSrc;           /* source-sized rotated picture */
static SDL_Surface *sSurface;       /* 320x240 ARGB8888 game screen */
static SDL_Renderer *sSw;           /* software renderer targeting sSurface */
static int sOutW = PANEL_W;
static int sOutH = PANEL_H;
static int sReady;

static inline uint16_t rgb565(uint32_t p)
{
    return (uint16_t)((((p >> 16) & 0xF8u) << 8) |
                      (((p >> 8) & 0xFCu) << 3) |
                      ((p >> 3) & 0x1Fu));
}

static void draw_string(int x, int y, int scale, const char *text, int max_chars)
{
    char line[128];
    int line_len = 0;
    int cx = x;
    int cy = y;

    if (sSw == NULL) {
        return;
    }

    while (*text != '\0') {
        unsigned char ch = (unsigned char)*text++;
        if (ch == '\r') {
            continue;
        }
        if (ch == '\n' || line_len >= max_chars) {
            line[line_len] = '\0';
            line_len = 0;
            cx = x;
            cy += 9 * scale;
            if (ch == '\n') {
                continue;
            }
        }
        if (ch < 32 || ch > 126) {
            ch = '?';
        }
        line[line_len++] = (char)ch;
        {
            const unsigned char *glyph = a30_font5x8[ch - 32];
            int col, row;
            for (col = 0; col < 5; col++) {
                for (row = 0; row < 8; row++) {
                    if (glyph[col] & (1u << row)) {
                        SDL_Rect r;
                        r.x = cx + col * scale;
                        r.y = cy + row * scale;
                        r.w = scale;
                        r.h = scale;
                        SDL_RenderFillRect(sSw, &r);
                    }
                }
            }
        }
        cx += 6 * scale;
    }
}

void A30_ShowError(const char *title, const char *message)
{
    Uint32 start;

    A30_Log("A30 ERROR: %s: %s\n", title ? title : "", message ? message : "");

    if (!sReady || sSw == NULL || sSurface == NULL) {
        return;
    }

    SDL_RenderSetClipRect(sSw, NULL);
    SDL_SetRenderDrawColor(sSw, 0, 0, 0, 255);
    SDL_RenderClear(sSw);
    SDL_SetRenderDrawColor(sSw, 255, 255, 255, 255);
    draw_string(8, 10, 3, title ? title : "ERROR", 30);
    SDL_SetRenderDrawColor(sSw, 220, 220, 220, 255);
    draw_string(8, 48, 2, message ? message : "", 30);
    A30_Present();

    start = SDL_GetTicks();
    while ((SDL_GetTicks() - start) < 10000u && !A30_TermRequested()) {
        SDL_Event ev;
        int quit = 0;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_KEYDOWN || ev.type == SDL_QUIT ||
                ev.type == SDL_WINDOWEVENT) {
                if (ev.type == SDL_QUIT ||
                    (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE)) {
                    quit = 1;
                } else if (ev.type == SDL_KEYDOWN) {
                    quit = 1;
                }
            }
        }
        if (quit) {
            break;
        }
        SDL_Delay(50);
    }
}

int A30_VideoInit(void)
{
    SDL_RendererInfo info;

    sReady = 0;

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    SDL_ShowCursor(SDL_DISABLE);

    sWin = SDL_CreateWindow("DoomRPG", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                            PANEL_W, PANEL_H,
                            SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_OPENGL);
    if (sWin == NULL) {
        A30_Log("A30: SDL_CreateWindow(OPENGL): %s\n", SDL_GetError());
        sWin = SDL_CreateWindow("DoomRPG", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                PANEL_W, PANEL_H, SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN);
        if (sWin == NULL) {
            A30_Log("A30: SDL_CreateWindow: %s\n", SDL_GetError());
            return 0;
        }
    }

    sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_ACCELERATED);
    if (sRen == NULL) {
        A30_Log("A30: accelerated renderer: %s\n", SDL_GetError());
        sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_SOFTWARE);
    }
    if (sRen == NULL) {
        A30_Log("A30: SDL_CreateRenderer: %s\n", SDL_GetError());
        goto fail;
    }

    if (SDL_GetRendererOutputSize(sRen, &sOutW, &sOutH) != 0 || sOutW <= 0 || sOutH <= 0) {
        sOutW = PANEL_W;
        sOutH = PANEL_H;
    }

    sTex = SDL_CreateTexture(sRen, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                             sOutW, sOutH);
    if (sTex == NULL) {
        A30_Log("A30: present texture: %s\n", SDL_GetError());
        goto fail;
    }

    sRot = (uint16_t *)malloc((size_t)sOutW * (size_t)sOutH * sizeof(uint16_t));
    if (sRot == NULL) {
        A30_Log("A30: out of memory for the panel buffer\n");
        goto fail;
    }

    /* Source-sized path used by the optional bilinear filter.  Keeping the
     * texture at 240x320 lets the accelerated renderer do the final 2x scale
     * with linear filtering instead of doing it per pixel on the CPU. */
    sRotSrc = (uint16_t *)malloc((size_t)GAME_H * (size_t)GAME_W * sizeof(uint16_t));
    if (sRotSrc == NULL) {
        A30_Log("A30: out of memory for the filtered buffer (filter disabled)\n");
    }
    sTexSrc = SDL_CreateTexture(sRen, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                                GAME_H, GAME_W);
    if (sTexSrc == NULL) {
        A30_Log("A30: filtered texture unavailable (filter disabled): %s\n", SDL_GetError());
    }

    sSurface = SDL_CreateRGBSurface(0, GAME_W, GAME_H, 32,
                                    0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0);
    if (sSurface == NULL) {
        A30_Log("A30: game surface: %s\n", SDL_GetError());
        goto fail;
    }

    sSw = SDL_CreateSoftwareRenderer(sSurface);
    if (sSw == NULL) {
        A30_Log("A30: software renderer: %s\n", SDL_GetError());
        goto fail;
    }

    SDL_SetRenderDrawColor(sSw, 0, 0, 0, 255);
    SDL_RenderClear(sSw);
    SDL_RenderSetClipRect(sSw, NULL);

    sdlVideo.window = sWin;
    sdlVideo.renderer = sSw;
    sdlVideo.rendererW = GAME_W;
    sdlVideo.rendererH = GAME_H;

    if (SDL_GetRendererInfo(sRen, &info) == 0) {
        A30_Log("A30: presenter %s, output %dx%d; game screen %dx%d\n",
                info.name, sOutW, sOutH, GAME_W, GAME_H);
    }
    A30_Log("A30: SDL video driver %s\n",
            SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "?");
    A30_Log("A30: bilinear filter %s\n", sdlVideo.bilinearFilter ? "on" : "off");

    sReady = 1;
    return 1;

fail:
    A30_VideoShutdown();
    return 0;
}

void A30_VideoShutdown(void)
{
    sReady = 0;
    if (sSw != NULL) {
        SDL_DestroyRenderer(sSw);
        sSw = NULL;
    }
    if (sSurface != NULL) {
        SDL_FreeSurface(sSurface);
        sSurface = NULL;
    }
    if (sTex != NULL) {
        SDL_DestroyTexture(sTex);
        sTex = NULL;
    }
    if (sTexSrc != NULL) {
        SDL_DestroyTexture(sTexSrc);
        sTexSrc = NULL;
    }
    free(sRotSrc);
    sRotSrc = NULL;
    if (sRen != NULL) {
        SDL_DestroyRenderer(sRen);
        sRen = NULL;
    }
    if (sWin != NULL) {
        SDL_DestroyWindow(sWin);
        sWin = NULL;
    }
    free(sRot);
    sRot = NULL;
    sdlVideo.window = NULL;
    sdlVideo.renderer = NULL;
}

int A30_VideoReady(void)
{
    return sReady;
}

SDL_Renderer *A30_GetGameRenderer(void)
{
    return sSw;
}

static void present_bilinear(const uint32_t *src, int spitch)
{
    int cutscene = (doomRpg != NULL && doomRpg->doomCanvas != NULL &&
                    doomRpg->doomCanvas->state == ST_INTRO);
    int size = (sOutW < sOutH) ? sOutW : sOutH;

    if (cutscene) {
        int cx = doomRpg->doomCanvas->SCR_CX - 64;
        int cy = doomRpg->doomCanvas->SCR_CY - 64;
        int cw = 128;
        int ch = 128;
        SDL_Rect srcRect, dstRect;
        int x, y;

        if (cx < 0) { cw += cx; cx = 0; }
        if (cy < 0) { ch += cy; cy = 0; }
        if (cx + cw > GAME_W) { cw = GAME_W - cx; }
        if (cy + ch > GAME_H) { ch = GAME_H - cy; }
        if (cw <= 0 || ch <= 0) {
            return;
        }

        /* Rotate the 128x128 prologue box to the top-left of the source
         * texture, then let the renderer scale it to a centred square. */
        for (y = 0; y < ch; y++) {
            const uint32_t *row = src + (size_t)(cy + y) * spitch + cx;
            int rx = y;
            for (x = 0; x < cw; x++) {
                int ry = (cw - 1) - x;
                sRotSrc[(size_t)ry * GAME_H + rx] = rgb565(row[x]);
            }
        }

        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.w = cw;
        srcRect.h = ch;
        dstRect.x = (sOutW - size) / 2;
        dstRect.y = (sOutH - size) / 2;
        dstRect.w = size;
        dstRect.h = size;

        SDL_UpdateTexture(sTexSrc, &srcRect, sRotSrc, GAME_H * (int)sizeof(uint16_t));
        SDL_SetTextureScaleMode(sTexSrc, SDL_ScaleModeLinear);
        SDL_RenderClear(sRen);
        SDL_RenderCopy(sRen, sTexSrc, &srcRect, &dstRect);
        SDL_RenderPresent(sRen);
        return;
    }

    /* Rotate the whole 320x240 screen into a 240x320 texture; the renderer
     * performs the final 2x scale with linear filtering. */
    {
        int x, y;
        for (y = 0; y < GAME_H; y++) {
            const uint32_t *row = src + (size_t)y * spitch;
            int rx = y;
            for (x = 0; x < GAME_W; x++) {
                int ry = (GAME_W - 1) - x;
                sRotSrc[(size_t)ry * GAME_H + rx] = rgb565(row[x]);
            }
        }
        SDL_UpdateTexture(sTexSrc, NULL, sRotSrc, GAME_H * (int)sizeof(uint16_t));
        SDL_SetTextureScaleMode(sTexSrc, SDL_ScaleModeLinear);
        SDL_RenderClear(sRen);
        SDL_RenderCopy(sRen, sTexSrc, NULL, NULL);
        SDL_RenderPresent(sRen);
    }
}

void A30_Present(void)
{
    const uint32_t *src;
    int spitch;
    int ly, lx;

    if (!sReady || sSurface == NULL || sSurface->pixels == NULL || sRot == NULL || sTex == NULL) {
        return;
    }

    src = (const uint32_t *)sSurface->pixels;
    spitch = sSurface->pitch / 4;

    if (sdlVideo.bilinearFilter && sRotSrc != NULL && sTexSrc != NULL) {
        present_bilinear(src, spitch);
        return;
    }

    /* The prologue/cutscene is authored inside a centered 128x128 box.
     * Enlarge that box uniformly to the full game height (240x240 in game
     * coordinates), which becomes a centered 480x480 square on the portrait
     * panel.  This keeps the art and story text undistorted. */
    if (doomRpg != NULL && doomRpg->doomCanvas != NULL &&
        doomRpg->doomCanvas->state == ST_INTRO) {
        int cx = doomRpg->doomCanvas->SCR_CX - 64;
        int cy = doomRpg->doomCanvas->SCR_CY - 64;
        int cw = 128;
        int ch = 128;
        int size = (sOutW < sOutH) ? sOutW : sOutH;
        int dx = (sOutW - size) / 2;
        int dy = (sOutH - size) / 2;
        int oy, ox;

        if (cx < 0) { cw += cx; cx = 0; }
        if (cy < 0) { ch += cy; cy = 0; }
        if (cx + cw > sSurface->w) { cw = sSurface->w - cx; }
        if (cy + ch > sSurface->h) { ch = sSurface->h - cy; }

        if (cw > 0 && ch > 0) {
            memset(sRot, 0, (size_t)sOutW * (size_t)sOutH * sizeof(uint16_t));
            for (oy = 0; oy < size; oy++) {
                int gx = cx + (size - 1 - oy) * cw / size;
                uint16_t *dst = sRot + (size_t)(dy + oy) * sOutW + dx;

                for (ox = 0; ox < size; ox++) {
                    int gy = cy + ox * ch / size;
                    dst[ox] = rgb565(src[(size_t)gy * spitch + gx]);
                }
            }
            goto present;
        }
    }

    if (sOutW == PANEL_W && sOutH == PANEL_H && sSurface->w == GAME_W && sSurface->h == GAME_H) {
        /* Exact 2x, -90 degrees: one source pixel becomes a 2x2 panel block. */
        for (ly = 0; ly < GAME_H; ly++) {
            const uint32_t *row = src + (size_t)ly * spitch;
            int px = ly * 2;
            for (lx = 0; lx < GAME_W; lx++) {
                uint16_t c = rgb565(row[lx]);
                int py = (PANEL_H - 1) - lx * 2;
                sRot[(size_t)py * PANEL_W + px] = c;
                sRot[(size_t)py * PANEL_W + px + 1] = c;
                sRot[(size_t)(py - 1) * PANEL_W + px] = c;
                sRot[(size_t)(py - 1) * PANEL_W + px + 1] = c;
            }
        }
    } else {
        /* Unexpected panel size: inverse-map each output pixel. */
        int oy, ox;
        for (oy = 0; oy < sOutH; oy++) {
            int sx = (sOutH - 1 - oy) * GAME_W / sOutH;
            if (sx < 0) sx = 0;
            if (sx >= GAME_W) sx = GAME_W - 1;
            for (ox = 0; ox < sOutW; ox++) {
                int sy = ox * GAME_H / sOutW;
                if (sy < 0) sy = 0;
                if (sy >= GAME_H) sy = GAME_H - 1;
                sRot[(size_t)oy * sOutW + ox] = rgb565(src[(size_t)sy * spitch + sx]);
            }
        }
    }

present:
    if (SDL_UpdateTexture(sTex, NULL, sRot, sOutW * (int)sizeof(uint16_t)) != 0) {
        return;
    }
    SDL_SetRenderDrawColor(sRen, 0, 0, 0, 255);
    SDL_RenderClear(sRen);
    SDL_RenderCopy(sRen, sTex, NULL, NULL);
    SDL_RenderPresent(sRen);
}
