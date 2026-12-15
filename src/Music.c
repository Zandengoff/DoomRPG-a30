/* Music.c -- music playback abstraction.
 *
 * Desktop: the original FluidSynth player, unchanged in behaviour.
 * Miyoo A30: TinySoundFont + TinyMidiLoader, mixed through SDL_mixer's music
 * hook so WAV effects keep using the same audio device.
 */
#include "Music.h"

#include <SDL.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "DoomRPG.h"

#if defined(MIYOO_A30)

#include "a30/a30_platform.h"
#include "third_party/tsf.h"
#include "third_party/tml.h"

struct Music_s
{
    tml_message *messages;
};

static tsf *gSynth;
static int gRate = 44100;
static int gReady;
static int gVolume = 100;
static Music_t *gCurrent;
static tml_message *gNext;
static double gTimeMs;
static int gLoop;
static int gPlaying;

static void reset_channels(void)
{
    int ch;

    for (ch = 0; ch < 16; ch++) {
        tsf_channel_midi_control(gSynth, ch, 121, 0); /* ALL_CTRL_OFF */
        tsf_channel_set_presetnumber(gSynth, ch, 0, ch == 9);
        tsf_channel_set_pitchwheel(gSynth, ch, 8192);
    }
}

static void process_message(const tml_message *msg)
{
    if (gSynth == NULL || msg == NULL) {
        return;
    }

    switch (msg->type) {
    case TML_NOTE_ON:
        if (msg->velocity > 0) {
            tsf_channel_note_on(gSynth, msg->channel, msg->key,
                                (float)msg->velocity / 127.0f);
        } else {
            tsf_channel_note_off(gSynth, msg->channel, msg->key);
        }
        break;
    case TML_NOTE_OFF:
        tsf_channel_note_off(gSynth, msg->channel, msg->key);
        break;
    case TML_PROGRAM_CHANGE:
        tsf_channel_set_presetnumber(gSynth, msg->channel, msg->program,
                                     msg->channel == 9);
        break;
    case TML_CONTROL_CHANGE:
        tsf_channel_midi_control(gSynth, msg->channel, msg->control,
                                 msg->control_value);
        break;
    case TML_PITCH_BEND:
        tsf_channel_set_pitchwheel(gSynth, msg->channel, msg->pitch_bend);
        break;
    default:
        break;
    }
}

static void music_callback(void *udata, Uint8 *stream, int len)
{
    short *out = (short *)stream;
    int frames = len / (int)(2 * sizeof(short));
    int pos = 0;
    int vol;

    (void)udata;

    SDL_memset(stream, 0, len);
    if (!gReady || gSynth == NULL || !gPlaying || gCurrent == NULL) {
        return;
    }

    /* Loop only after the previous pass's release tails have died away. */
    if (gNext == NULL && gLoop && tsf_active_voice_count(gSynth) == 0) {
        tsf_reset(gSynth);
        reset_channels();
        gNext = gCurrent->messages;
        gTimeMs = 0.0;
    }

    while (pos < frames) {
        int n = frames - pos;

        if (gNext != NULL && (double)gNext->time <= gTimeMs) {
            process_message(gNext);
            gNext = gNext->next;
            continue;
        }

        if (gNext != NULL) {
            double until = ((double)gNext->time - gTimeMs) * (double)gRate / 1000.0;
            if (until < 1.0) {
                until = 1.0;
            }
            if (until < (double)n) {
                n = (int)until;
            }
        }

        if (n <= 0) {
            n = 1;
        }
        tsf_render_short(gSynth, out + (size_t)pos * 2, n, 1);
        pos += n;
        gTimeMs += (double)n * 1000.0 / (double)gRate;
    }

    if (gNext == NULL && !gLoop && tsf_active_voice_count(gSynth) == 0) {
        gPlaying = 0;
    }

    vol = gVolume;
    if (vol < 0) vol = 0;
    if (vol > 100) vol = 100;
    if (vol != 100) {
        int i;
        int samples = frames * 2;
        for (i = 0; i < samples; i++) {
            out[i] = (short)(((int)out[i] * vol) / 100);
        }
    }
}

int Music_Init(void)
{
    const char *sf2 = A30_GetSoundfontPath();
    Uint16 format = 0;
    int channels = 0;

    gReady = 0;
    if (sf2 == NULL) {
        A30_Log("A30: gm.sf2 not found; music disabled\n");
        return 0;
    }
    if (!Mix_QuerySpec(&gRate, &format, &channels)) {
        A30_Log("A30: music: audio device is not open\n");
        return 0;
    }
    if (format != AUDIO_S16SYS || channels != 2) {
        A30_Log("A30: music: need S16 stereo, got format 0x%x/%d channels; disabled\n",
                format, channels);
        return 0;
    }

    gSynth = tsf_load_filename(sf2);
    if (gSynth == NULL) {
        A30_Log("A30: cannot load soundfont %s\n", sf2);
        return 0;
    }
    tsf_set_output(gSynth, TSF_STEREO_INTERLEAVED, gRate, -3.0f);
    Mix_HookMusic(music_callback, NULL);
    gReady = 1;
    A30_Log("A30: music ready: %s at %d Hz\n", sf2, gRate);
    return 1;
}

void Music_Shutdown(void)
{
    if (gReady) {
        Mix_HookMusic(NULL, NULL);
    }
    gReady = 0;
    gCurrent = NULL;
    gNext = NULL;
    gPlaying = 0;
    if (gSynth != NULL) {
        tsf_close(gSynth);
        gSynth = NULL;
    }
}

Music_t *Music_LoadFromMemory(const unsigned char *data, int size)
{
    Music_t *music;

    if (data == NULL || size <= 0) {
        return NULL;
    }

    music = (Music_t *)SDL_calloc(1, sizeof(*music));
    if (music == NULL) {
        return NULL;
    }
    music->messages = tml_load_memory(data, size);
    if (music->messages == NULL) {
        SDL_free(music);
        return NULL;
    }
    return music;
}

void Music_Free(Music_t *music)
{
    if (music == NULL) {
        return;
    }
    SDL_LockAudio();
    if (gCurrent == music) {
        gPlaying = 0;
        gCurrent = NULL;
        gNext = NULL;
        if (gSynth != NULL) {
            tsf_reset(gSynth);
        }
    }
    SDL_UnlockAudio();

    if (music->messages != NULL) {
        tml_free(music->messages);
    }
    SDL_free(music);
}

void Music_Play(Music_t *music, int loop)
{
    if (!gReady || music == NULL || music->messages == NULL) {
        return;
    }

    SDL_LockAudio();
    gCurrent = music;
    gNext = music->messages;
    gTimeMs = 0.0;
    gLoop = loop != 0;
    gPlaying = 1;
    tsf_reset(gSynth);
    reset_channels();
    SDL_UnlockAudio();
}

void Music_Stop(Music_t *music)
{
    (void)music;
    SDL_LockAudio();
    gPlaying = 0;
    gCurrent = NULL;
    gNext = NULL;
    if (gSynth != NULL) {
        tsf_reset(gSynth);
    }
    SDL_UnlockAudio();
}

void Music_SetVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    gVolume = volume;
}

int Music_IsPlaying(Music_t *music)
{
    return music != NULL && gCurrent == music && gPlaying;
}

#else /* desktop */

#include <fluidsynth.h>
#include "SDL_Video.h"

struct Music_s
{
    fluid_player_t *player;
};

int Music_Init(void)
{
    return 1;
}

void Music_Shutdown(void)
{
}

Music_t *Music_LoadFromMemory(const unsigned char *data, int size)
{
    Music_t *music;

    if (data == NULL || size <= 0 || fluidSynth.synth == NULL) {
        return NULL;
    }

    music = (Music_t *)SDL_calloc(1, sizeof(*music));
    if (music == NULL) {
        return NULL;
    }
    music->player = new_fluid_player(fluidSynth.synth);
    if (music->player == NULL) {
        SDL_free(music);
        return NULL;
    }
    if (fluid_player_add_mem(music->player, data, size) != FLUID_OK) {
        delete_fluid_player(music->player);
        SDL_free(music);
        return NULL;
    }
    return music;
}

void Music_Free(Music_t *music)
{
    if (music == NULL) {
        return;
    }
    if (music->player != NULL) {
        delete_fluid_player(music->player);
    }
    SDL_free(music);
}

void Music_Play(Music_t *music, int loop)
{
    if (music == NULL || music->player == NULL) {
        return;
    }
    fluid_player_set_loop(music->player, loop ? -1 : 0);
    fluid_player_play(music->player);
}

void Music_Stop(Music_t *music)
{
    if (music == NULL || music->player == NULL) {
        return;
    }
    if (fluid_player_get_status(music->player) == FLUID_PLAYER_PLAYING) {
        fluid_player_stop(music->player);
        fluid_player_seek(music->player, 0);
    }
}

void Music_SetVolume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    if (fluidSynth.settings != NULL) {
        fluid_settings_setnum(fluidSynth.settings, "synth.gain",
                              1.0 * (double)volume / 100.0);
    }
}

int Music_IsPlaying(Music_t *music)
{
    return music != NULL && music->player != NULL &&
           fluid_player_get_status(music->player) == FLUID_PLAYER_PLAYING;
}

#endif /* MIYOO_A30 */
