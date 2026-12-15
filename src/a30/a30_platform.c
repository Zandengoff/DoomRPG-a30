/* a30_platform.c -- paths, logging and the power-off signal for the Miyoo A30.
 *
 * The desktop port opens "DoomRPG.zip", "gm.sf2" and its save files relative
 * to the current directory.  A30PORTS launches us from the game folder, so we
 * keep the assets there and move the save files into data/ (the same layout
 * the other A30 ports use).
 */
#include "a30_platform.h"

#include <SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <zlib.h>

#include "../Z_Zip.h"

static char g_basedir[PATH_MAX];
static char g_savedir[PATH_MAX];
static char g_zip[PATH_MAX];
static char g_sf2[PATH_MAX];
static volatile sig_atomic_t g_term;

void A30_Log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fflush(stderr);
}

static void copy_str(char *dst, size_t size, const char *src)
{
    if (size == 0) {
        return;
    }
    snprintf(dst, size, "%s", src);
}

static int file_readable(const char *path)
{
    return path != NULL && path[0] != '\0' && access(path, R_OK) == 0;
}

static int find_asset(const char *name, const char *explicit_path,
                      char *out, size_t out_size)
{
    char candidate[PATH_MAX];
    static const char *const roots[] = {
        "/mnt/SDCARD/Roms/A30PORTS",
        "/mnt/SDCARD/Roms/A30PORTS/DoomRPG",
    };
    size_t i;

    if (explicit_path != NULL && explicit_path[0] != '\0') {
        if (file_readable(explicit_path)) {
            copy_str(out, out_size, explicit_path);
            return 1;
        }
        A30_Log("A30: requested path does not exist: %s\n", explicit_path);
    }

    snprintf(candidate, sizeof(candidate), "%s/%s", g_basedir, name);
    if (file_readable(candidate)) { copy_str(out, out_size, candidate); return 1; }

    snprintf(candidate, sizeof(candidate), "%s/%s", g_savedir, name);
    if (file_readable(candidate)) { copy_str(out, out_size, candidate); return 1; }

    snprintf(candidate, sizeof(candidate), "%s/assets/%s", g_basedir, name);
    if (file_readable(candidate)) { copy_str(out, out_size, candidate); return 1; }

    snprintf(candidate, sizeof(candidate), "%s/../%s", g_basedir, name);
    if (file_readable(candidate)) { copy_str(out, out_size, candidate); return 1; }

    for (i = 0; i < sizeof(roots) / sizeof(roots[0]); i++) {
        snprintf(candidate, sizeof(candidate), "%s/%s", roots[i], name);
        if (file_readable(candidate)) { copy_str(out, out_size, candidate); return 1; }
    }

    return 0;
}

static void executable_dir(char *out, size_t out_size)
{
    char path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);

    if (len > 0) {
        char *slash;
        path[len] = '\0';
        slash = strrchr(path, '/');
        if (slash != NULL) {
            *slash = '\0';
            copy_str(out, out_size, path);
            return;
        }
    }

    if (getcwd(out, out_size) == NULL) {
        copy_str(out, out_size, ".");
    }
}

void A30_InitPaths(int argc, char **argv)
{
    const char *basedir_arg = NULL;
    const char *savedir_arg = NULL;
    const char *zip_arg = NULL;
    const char *sf2_arg = NULL;
    int i;

    executable_dir(g_basedir, sizeof(g_basedir));

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--basedir") == 0 && i + 1 < argc) {
            basedir_arg = argv[++i];
        } else if (strcmp(argv[i], "--savedir") == 0 && i + 1 < argc) {
            savedir_arg = argv[++i];
        } else if (strcmp(argv[i], "--zip") == 0 && i + 1 < argc) {
            zip_arg = argv[++i];
        } else if (strcmp(argv[i], "--sf2") == 0 && i + 1 < argc) {
            sf2_arg = argv[++i];
        }
    }

    if (basedir_arg != NULL) {
        copy_str(g_basedir, sizeof(g_basedir), basedir_arg);
    }
    if (savedir_arg != NULL) {
        copy_str(g_savedir, sizeof(g_savedir), savedir_arg);
    } else {
        snprintf(g_savedir, sizeof(g_savedir), "%s/data", g_basedir);
    }

    if (mkdir(g_savedir, 0755) != 0 && errno != EEXIST) {
        A30_Log("A30: cannot create save directory %s: %s\n", g_savedir, strerror(errno));
    }
    if (chdir(g_savedir) != 0) {
        A30_Log("A30: cannot enter save directory %s: %s\n", g_savedir, strerror(errno));
    }

    find_asset("DoomRPG.zip", zip_arg, g_zip, sizeof(g_zip));
    find_asset("gm.sf2", sf2_arg, g_sf2, sizeof(g_sf2));

    A30_Log("A30: basedir %s\n", g_basedir);
    A30_Log("A30: savedir %s\n", g_savedir);
    A30_Log("A30: zip     %s\n", g_zip[0] ? g_zip : "(missing)");
    A30_Log("A30: sf2     %s\n", g_sf2[0] ? g_sf2 : "(missing)");
    A30_RumbleInit();
}

const char *A30_GetZipPath(void)
{
    return g_zip[0] ? g_zip : NULL;
}

const char *A30_GetSoundfontPath(void)
{
    return g_sf2[0] ? g_sf2 : NULL;
}

const char *A30_GetSaveDir(void)
{
    return g_savedir;
}

static void term_handler(int sig)
{
    (void)sig;
    g_term = 1;
}

void A30_InstallSignalHandlers(void)
{
    signal(SIGTERM, term_handler);
    signal(SIGINT, term_handler);
    signal(SIGHUP, term_handler);
    signal(SIGPIPE, SIG_IGN);
}

int A30_TermRequested(void)
{
    return g_term != 0;
}

/* ---- Rumble: A30 duty-cycle strengths, chosen in the game's menu ----
 *
 * The A30 vibrator only exposes a timed on/off switch:
 *   /sys/devices/virtual/timed_output/vibrator/enable
 * Writing N starts the motor for N milliseconds; there is no amplitude
 * control.  Strong therefore drives it continuously, while Weak and Medium
 * pulse it at a fixed period to lower the average strength.
 *
 * The level is chosen in Options > Input > Controller > Rumble and saved in
 * the game's Config.  It no longer follows spruceOS's system Rumble setting.
 *
 * Doom RPG's rumbles are short bursts (roughly 150-500 ms for damage, death,
 * etc.), so the softer levels use fixed duty cycles tuned for those bursts:
 * Weak is 3 ms on / 19.2 ms period (15.625%) and Medium is 10 ms on /
 * 15.238 ms period (65.625%).  Strong stays continuous.
 */
#define RUMBLE_OFF    0
#define RUMBLE_WEAK   1
#define RUMBLE_MEDIUM 2
#define RUMBLE_STRONG 3

/* Pulse length and loop period for each intensity.  Weak is half the previous
 * 31.25% setting: 3 ms on / 19.2 ms period = 15.625%. */
#define RUMBLE_MEDIUM_PULSE_MS  10
#define RUMBLE_MEDIUM_PERIOD_US 15238
#define RUMBLE_WEAK_PULSE_MS    3
#define RUMBLE_WEAK_PERIOD_US   19200

#define A30_VIBRATOR    "/sys/devices/virtual/timed_output/vibrator/enable"

static pthread_mutex_t sRumbleLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sRumbleCond = PTHREAD_COND_INITIALIZER;
static pthread_once_t sRumbleOnce = PTHREAD_ONCE_INIT;
static int sRumbleGen;
static int sRumbleMode;
static int sRumbleIntensity = RUMBLE_MEDIUM;
static int sRumbleMs;
static int sRumbleQuit;
static int sRumbleStarted;

static void rumble_write(const char *value)
{
    static int warned;
    int fd = open(A30_VIBRATOR, O_WRONLY);

    if (fd < 0) {
        if (!warned) {
            A30_Log("A30: vibration motor unavailable: %s\n", strerror(errno));
            warned = 1;
        }
        return;
    }
    {
        ssize_t ignored = write(fd, value, strlen(value));
        (void)ignored;
    }
    close(fd);
}

static const char *rumble_intensity_name(int intensity)
{
    switch (intensity) {
    case RUMBLE_OFF:    return "Off";
    case RUMBLE_WEAK:   return "Weak";
    case RUMBLE_STRONG: return "Strong";
    case RUMBLE_MEDIUM:
    default:            return "Medium";
    }
}

static void *rumble_worker(void *arg)
{
    int mygen = 0;

    (void)arg;
    for (;;) {
        int mode;
        int ms;

        pthread_mutex_lock(&sRumbleLock);
        while (!sRumbleQuit && sRumbleGen == mygen) {
            pthread_cond_wait(&sRumbleCond, &sRumbleLock);
        }
        if (sRumbleQuit) {
            pthread_mutex_unlock(&sRumbleLock);
            break;
        }
        mygen = sRumbleGen;
        mode = sRumbleMode;
        ms = sRumbleMs;
        pthread_mutex_unlock(&sRumbleLock);

        if (mode == RUMBLE_OFF || ms <= 0) {
            continue;
        }

        if (mode == RUMBLE_STRONG) {
            char value[24];
            snprintf(value, sizeof(value), "%d\n", ms);

            pthread_mutex_lock(&sRumbleLock);
            if (sRumbleGen == mygen) {
                rumble_write(value);
            }
            pthread_mutex_unlock(&sRumbleLock);

            {
                int elapsed = 0;
                while (elapsed < ms) {
                    int changed;
                    usleep(10 * 1000);
                    elapsed += 10;
                    pthread_mutex_lock(&sRumbleLock);
                    changed = (sRumbleGen != mygen);
                    pthread_mutex_unlock(&sRumbleLock);
                    if (changed) {
                        break;
                    }
                }
            }

            pthread_mutex_lock(&sRumbleLock);
            if (sRumbleGen == mygen) {
                rumble_write("0\n");
            }
            pthread_mutex_unlock(&sRumbleLock);
        }
        else {
            int pulse_ms = (mode == RUMBLE_MEDIUM) ? RUMBLE_MEDIUM_PULSE_MS : RUMBLE_WEAK_PULSE_MS;
            int period_us = (mode == RUMBLE_MEDIUM) ? RUMBLE_MEDIUM_PERIOD_US : RUMBLE_WEAK_PERIOD_US;
            int duration_us = ms * 1000;
            char pulse[8];
            int elapsed_us = 0;

            snprintf(pulse, sizeof(pulse), "%d\n", pulse_ms);

            while (elapsed_us < duration_us) {
                int changed;

                pthread_mutex_lock(&sRumbleLock);
                changed = (sRumbleGen != mygen);
                if (!changed) {
                    rumble_write(pulse);
                }
                pthread_mutex_unlock(&sRumbleLock);
                if (changed) {
                    break;
                }

                usleep(period_us);
                elapsed_us += period_us;
            }

            pthread_mutex_lock(&sRumbleLock);
            if (sRumbleGen == mygen) {
                rumble_write("0\n");
            }
            pthread_mutex_unlock(&sRumbleLock);
        }
    }
    return NULL;
}

static void start_rumble_worker(void)
{
    pthread_t tid;

    if (pthread_create(&tid, NULL, rumble_worker, NULL) == 0) {
        pthread_detach(tid);
        sRumbleStarted = 1;
    }
    else {
        A30_Log("A30: could not start the rumble worker\n");
    }
}

void A30_RumbleSetIntensity(int intensity)
{
    if (intensity < RUMBLE_OFF || intensity > RUMBLE_STRONG) {
        intensity = RUMBLE_MEDIUM;
    }

    pthread_mutex_lock(&sRumbleLock);
    if (sRumbleIntensity != intensity) {
        sRumbleIntensity = intensity;
        A30_Log("A30: rumble intensity %s\n", rumble_intensity_name(intensity));
    }
    pthread_mutex_unlock(&sRumbleLock);
}

void A30_RumbleInit(void)
{
    A30_RumbleSetIntensity(RUMBLE_MEDIUM);
}

void A30_Rumble(int ms)
{
    int mode;

    if (ms < 0) {
        ms = 0;
    }

    pthread_mutex_lock(&sRumbleLock);
    mode = sRumbleIntensity;
    sRumbleGen++;
    if (mode == RUMBLE_OFF || ms == 0) {
        sRumbleMode = RUMBLE_OFF;
        sRumbleMs = 0;
        rumble_write("0\n");
        pthread_cond_broadcast(&sRumbleCond);
        pthread_mutex_unlock(&sRumbleLock);
        return;
    }
    sRumbleMode = mode;
    sRumbleMs = ms;
    pthread_cond_broadcast(&sRumbleCond);
    pthread_mutex_unlock(&sRumbleLock);

    pthread_once(&sRumbleOnce, start_rumble_worker);
    if (!sRumbleStarted) {
        /* Fallback if the worker could not be created: a single full-strength
         * pulse is better than none. */
        char value[24];
        snprintf(value, sizeof(value), "%d\n", ms);
        rumble_write(value);
    }
}

/* ---- First-run menu artwork ---------------------------------------------
 *
 * spruceOS shows a Ports entry's artwork from ../Imgs/<name>.png.  The A30
 * firmware has no unzip, so publish the Doom RPG logo from the archive the
 * game already reads.  Only write it when missing, so a player's own image is
 * never overwritten and a deleted one comes back on the next launch.
 */
#define MENU_LOGO_W 152
#define MENU_LOGO_H 144
#define MENU_LOGO_NAME "DoomRPG"

static void logo_put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int logo_png_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len)
{
    uint8_t buf[4];
    uLong crc;

    logo_put_be32(buf, len);
    if (fwrite(buf, 1, 4, f) != 4 || fwrite(type, 1, 4, f) != 4) {
        return -1;
    }
    if (len != 0 && fwrite(data, 1, len, f) != len) {
        return -1;
    }

    crc = crc32(0L, (const Bytef *)type, 4);
    if (len != 0) {
        crc = crc32(crc, data, len);
    }
    logo_put_be32(buf, (uint32_t)crc);
    if (fwrite(buf, 1, 4, f) != 4) {
        return -1;
    }
    return 0;
}

static int logo_write_png(const char *path, int w, int h, const uint8_t *rgba)
{
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    uint8_t ihdr[13];
    uint8_t *raw = NULL;
    uint8_t *zdata = NULL;
    size_t row = 1 + (size_t)w * 4;
    size_t rawlen = row * (size_t)h;
    uLongf zlen;
    int y, ok = -1;
    FILE *f = fopen(path, "wb");

    if (f == NULL) {
        return -1;
    }

    logo_put_be32(ihdr, (uint32_t)w);
    logo_put_be32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8;  /* bit depth */
    ihdr[9] = 6;  /* RGBA */
    ihdr[10] = 0; /* deflate */
    ihdr[11] = 0; /* filter */
    ihdr[12] = 0; /* no interlace */

    raw = malloc(rawlen);
    zdata = malloc((size_t)compressBound((uLong)rawlen));
    if (raw == NULL || zdata == NULL) {
        goto done;
    }

    for (y = 0; y < h; y++) {
        raw[y * row] = 0; /* filter: none */
        memcpy(raw + y * row + 1, rgba + (size_t)y * w * 4, (size_t)w * 4);
    }

    zlen = (uLongf)compressBound((uLong)rawlen);
    if (compress2(zdata, &zlen, raw, (uLong)rawlen, Z_DEFAULT_COMPRESSION) != Z_OK) {
        goto done;
    }

    if (fwrite(sig, 1, sizeof(sig), f) != sizeof(sig) ||
        logo_png_chunk(f, "IHDR", ihdr, 13) != 0 ||
        logo_png_chunk(f, "IDAT", zdata, (uint32_t)zlen) != 0 ||
        logo_png_chunk(f, "IEND", NULL, 0) != 0) {
        goto done;
    }
    ok = 0;

done:
    free(raw);
    free(zdata);
    if (fclose(f) != 0) {
        ok = -1;
    }
    return ok;
}

void A30_EnsureMenuLogo(void)
{
    char imgs[PATH_MAX];
    char png[PATH_MAX];
    char qoi[PATH_MAX];
    unsigned char *bmpData;
    SDL_RWops *rw;
    SDL_Surface *bmp;
    SDL_Surface *rgba;
    uint8_t *out;
    int bmpSize = 0;
    int sw, sh, dw, dh, ox, oy, x, y;

    snprintf(imgs, sizeof(imgs), "%s/../Imgs", g_basedir);
    snprintf(png, sizeof(png), "%s/" MENU_LOGO_NAME ".png", imgs);
    snprintf(qoi, sizeof(qoi), "%s/" MENU_LOGO_NAME ".qoi", imgs);

    if (access(png, F_OK) == 0 || access(qoi, F_OK) == 0) {
        return;
    }

    bmpData = readZipFileEntryOptional("j.bmp", &zipFile, &bmpSize);
    if (bmpData == NULL || bmpSize <= 0) {
        A30_Log("A30: no j.bmp; leaving the menu artwork alone\n");
        if (bmpData != NULL) {
            SDL_free(bmpData);
        }
        return;
    }

    rw = SDL_RWFromMem(bmpData, bmpSize);
    if (rw == NULL) {
        A30_Log("A30: cannot open j.bmp for the menu artwork\n");
        SDL_free(bmpData);
        return;
    }

    bmp = SDL_LoadBMP_RW(rw, SDL_TRUE);
    SDL_free(bmpData);
    if (bmp == NULL) {
        A30_Log("A30: cannot decode j.bmp: %s\n", SDL_GetError());
        return;
    }

    rgba = SDL_ConvertSurfaceFormat(bmp, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(bmp);
    if (rgba == NULL) {
        A30_Log("A30: cannot convert j.bmp: %s\n", SDL_GetError());
        return;
    }

    out = SDL_calloc((size_t)MENU_LOGO_W * MENU_LOGO_H, 4);
    if (out == NULL) {
        SDL_FreeSurface(rgba);
        return;
    }

    if (SDL_LockSurface(rgba) == 0) {
        sw = rgba->w;
        sh = rgba->h;
        dw = sw * MENU_LOGO_H / sh;
        dh = sh * MENU_LOGO_W / sw;
        if (dw > MENU_LOGO_W) {
            dw = MENU_LOGO_W;
            dh = sh * dw / sw;
        }
        if (dh > MENU_LOGO_H) {
            dh = MENU_LOGO_H;
            dw = sw * dh / sh;
        }
        ox = (MENU_LOGO_W - dw) / 2;
        oy = (MENU_LOGO_H - dh) / 2;

        for (y = 0; y < dh; y++) {
            int sy = y * sh / dh;
            const uint8_t *srow = (const uint8_t *)rgba->pixels + (size_t)sy * rgba->pitch;
            for (x = 0; x < dw; x++) {
                int sx = x * sw / dw;
                const uint8_t *s = srow + (size_t)sx * 4;
                uint8_t *d = out + (((size_t)(oy + y) * MENU_LOGO_W) + (ox + x)) * 4;
                int key = (s[0] == 255 && s[1] == 0 && s[2] == 255);

                if (key) {
                    /* Fully transparent; clear the RGB too so no viewer can
                     * show a magenta fringe around the logo. */
                    d[0] = d[1] = d[2] = 0;
                    d[3] = 0;
                }
                else {
                    d[0] = s[0];
                    d[1] = s[1];
                    d[2] = s[2];
                    d[3] = 255;
                }
            }
        }
        SDL_UnlockSurface(rgba);
    }
    SDL_FreeSurface(rgba);

    if (mkdir(imgs, 0777) != 0 && errno != EEXIST) {
        A30_Log("A30: cannot create %s: %s\n", imgs, strerror(errno));
    }
    else if (logo_write_png(png, MENU_LOGO_W, MENU_LOGO_H, out) == 0) {
        A30_Log("A30: wrote menu artwork %s\n", png);
    }
    else {
        A30_Log("A30: cannot write %s\n", png);
    }

    SDL_free(out);
}
