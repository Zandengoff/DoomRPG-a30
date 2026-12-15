#ifndef A30_PLATFORM_H
#define A30_PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve --basedir/--savedir and the game's asset paths, create the save
 * directory and chdir into it (the game saves Config/Player/Player2/World as
 * relative files).  Call once at the start of main(). */
void A30_InitPaths(int argc, char **argv);

const char *A30_GetZipPath(void);        /* NULL when DoomRPG.zip is missing */
const char *A30_GetSoundfontPath(void);  /* NULL when gm.sf2 is missing */
const char *A30_GetSaveDir(void);

void A30_InstallSignalHandlers(void);
int A30_TermRequested(void);

/* Publish ../Imgs/DoomRPG.png from the archive's j.bmp when it is missing. */
void A30_EnsureMenuLogo(void);

/* Run the A30 vibration motor for ms milliseconds (0 stops it). */
void A30_Rumble(int ms);

/* Select the in-game rumble level: 0 off, 1 weak, 2 medium, 3 strong. */
void A30_RumbleSetIntensity(int intensity);

/* Set the default level before Config is loaded. */
void A30_RumbleInit(void);

void A30_Log(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* A30_PLATFORM_H */
