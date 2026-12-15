#ifndef MUSIC_H
#define MUSIC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque music player.  The desktop build wraps FluidSynth; the Miyoo A30
 * build wraps TinySoundFont + TinyMidiLoader and mixes through SDL_mixer. */
typedef struct Music_s Music_t;

/* Prepare the music backend.  A30: load gm.sf2 and install the mixer hook.
 * Desktop: FluidSynth is set up by SDL_InitAudio, so this is a no-op. */
int Music_Init(void);
void Music_Shutdown(void);

/* Load a complete Standard MIDI File from memory.  Returns NULL on failure. */
Music_t *Music_LoadFromMemory(const unsigned char *data, int size);
void Music_Free(Music_t *music);

void Music_Play(Music_t *music, int loop);
void Music_Stop(Music_t *music);

/* 0..100, matching Sound_t.volume. */
void Music_SetVolume(int volume);
int Music_IsPlaying(Music_t *music);

#ifdef __cplusplus
}
#endif

#endif /* MUSIC_H */
