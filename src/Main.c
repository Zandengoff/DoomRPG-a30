//Using SDL and standard IO
#include <SDL.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <zlib.h>

#include "Z_Zone.h"
#include "DoomRPG.h"
#include "DoomCanvas.h"
#include "Player.h"
#include "Hud.h"
#include "MenuSystem.h"
#include "SDL_Video.h"
#include "Z_Zip.h"

#ifdef MIYOO_A30
#include <unistd.h>
#include "a30/a30_input.h"
#include "a30/a30_overlay.h"
#include "a30/a30_platform.h"
#include "a30/a30_video.h"
#endif

extern DoomRPG_t* doomRpg;
int main(int argc, char* args[])
{
	SDL_Event ev;
	int		UpTime = 0;
	int		mouseTime = 0;
	int		key, oldKey, mouse_Button;

	/* Keep the device log useful even if the process dies mid-load. */
	setvbuf(stdout, NULL, _IONBF, 0);

#ifdef MIYOO_A30
	A30_InitPaths(argc, args);
	A30_InstallSignalHandlers();
	A30_InputInit();
#endif

	Z_Init();
	SDL_InitVideo();
	SDL_InitAudio();

#ifdef MIYOO_A30
	if (A30_GetZipPath() == NULL) {
		A30_ShowError("DOOM RPG",
			"DoomRPG.zip was not found.\n\n"
			"Put DoomRPG.zip next to the game\n"
			"or in its data/ folder.\n\n"
			"See README.txt for details.");
		_exit(1);
	}
	openZipFile(A30_GetZipPath(), &zipFile);
	A30_EnsureMenuLogo();
#else
	openZipFile("DoomRPG.zip", &zipFile);
#endif

	/*int size;
	byte* data;
	data = readZipFileEntry("c.bmp", &zipFile, &size);

	SDL_RWops* rw;
	rw = SDL_RWFromFile("c.bmp", "w");
	SDL_RWwrite(rw, data, sizeof(byte), size);
	SDL_RWclose(rw);

	SDL_free(data);

	closeZipFile(&zipFile);*/

	if (DoomRPG_Init() == 0) {
		DoomRPG_Error("Failed to initialize Doom Rpg\n");
	}

	//Hud_addMessage(doomRpg->hud, "Bienvenido a Doom RPG por GEC...");

#ifdef MIYOO_A30
	const Uint8* state = A30_GetKeyboardState();
#else
	const Uint8* state = SDL_GetKeyboardState(NULL);
#endif

	key = 0;
	oldKey = -1;
	
	
	while (doomRpg->closeApplet != true)
	{
#ifdef MIYOO_A30
		if (A30_TermRequested()) {
			doomRpg->closeApplet = true;
			break;
		}
#endif

		int currentTimeMillis = DoomRPG_GetUpTimeMS();

		mouse_Button = MOUSE_BUTTON_INVALID;

		while (SDL_PollEvent(&ev))
		{
#ifdef MIYOO_A30
			if (A30_InputEventIsHome(&ev)) {
				if (doomRpg != NULL) {
					doomRpg->closeApplet = true;
				}
				break;
			}
			if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
				if (A30_OverlayIsOpen()) {
					A30_OverlayHandleEvent(&ev);
					continue;
				}
				if (!(doomRpg != NULL && doomRpg->menuSystem != NULL && doomRpg->menuSystem->setBind) &&
					A30_OverlayShouldOpen(&ev)) {
					A30_OverlayOpen();
					A30_InputReset();
					continue;
				}
			}
			A30_InputHandleEvent(&ev);
#endif
			// check event type
			switch (ev.type) {

				// Mouse Event
				case SDL_MOUSEBUTTONDOWN:
				case SDL_MOUSEBUTTONUP:
				{
					Uint32 buttons = SDL_GetMouseState(NULL, NULL);

					if ((buttons & SDL_BUTTON_LMASK) != 0) {
						mouse_Button = MOUSE_BUTTON_LEFT;
					}
					else if ((buttons & SDL_BUTTON_MMASK) != 0) {
						mouse_Button = MOUSE_BUTTON_MIDDLE;
					}
					else if ((buttons & SDL_BUTTON_RMASK) != 0) {
						mouse_Button = MOUSE_BUTTON_RIGHT;
					}
					else if ((buttons & SDL_BUTTON_X1MASK) != 0) {
						mouse_Button = MOUSE_BUTTON_X1;
					}
					else if ((buttons & SDL_BUTTON_X2MASK) != 0) {
						mouse_Button = MOUSE_BUTTON_X2;
					}
					break;
				}

				case SDL_MOUSEWHEEL:
				{
					if (currentTimeMillis > mouseTime) {
						mouseTime = currentTimeMillis + 128;
						if (ev.wheel.y > 0) {
							mouse_Button = MOUSE_BUTTON_WHELL_UP;
						}
						else if (ev.wheel.y < 0) {
							mouse_Button = MOUSE_BUTTON_WHELL_DOWN;
						}
					}
					break;
				}

				case SDL_MOUSEMOTION:
				{
					if (!doomRpg->menuSystem->setBind) {
						if (currentTimeMillis > mouseTime) {
							mouseTime = currentTimeMillis + 128;
							int x = 0, y = 0;
							SDL_GetRelativeMouseState(&x, &y);

							int sensivity = (doomRpg->doomCanvas->mouseSensitivity * 1000) / 100;

							if (x <= -sensivity) {
								mouse_Button = MOUSE_BUTTON_MOTION_LEFT;
							}
							else if (x >= sensivity) {
								mouse_Button = MOUSE_BUTTON_MOTION_RIGHT;
							}

							if (doomRpg->doomCanvas->mouseYMove) {
								if (y <= -sensivity) {
									mouse_Button = MOUSE_BUTTON_MOTION_UP;
								}
								else if (y >= sensivity) {
									mouse_Button = MOUSE_BUTTON_MOTION_DOWN;
								}
							}
						}
					}
					break;
				}
				
				case SDL_WINDOWEVENT:
				{
					if (ev.window.event == SDL_WINDOWEVENT_RESIZED) {
						//printf("MESSAGE:Resizing window...\n");
						//SDL_Rect rect = { 0,0,640,480};
						//SDL_RenderSetViewport(sdlVideo.renderer, &rect);
						//resizeWindow();
					}

					if (ev.window.event == SDL_WINDOWEVENT_CLOSE) {
						SDL_Log("Window %d closed", ev.window.windowID);
						doomRpg->closeApplet = true;
						break;
					}

#ifndef MIYOO_A30
					if (ev.window.event != SDL_WINDOWEVENT_CLOSE)
					{
						int w, h;
						SDL_GetWindowSize(sdlVideo.window, &w, &h);
						SDL_WarpMouseInWindow(sdlVideo.window, w / 2, h / 2);
						SDL_GetRelativeMouseState(NULL, NULL);
					}
#endif
					break;
				}

				case SDL_QUIT:
				{
					doomRpg->closeApplet = true;
					break;
				}
			}

			key = DoomRPG_getEventKey(mouse_Button, state);
			if (key != oldKey) {
				//printf("oldKey %d\n", oldKey);
				//printf("key %d\n", key);

				oldKey = key;
				if (!doomRpg->menuSystem->setBind) {
					DoomCanvas_keyPressed(doomRpg->doomCanvas, key);
				}
				else {
					goto setBind;
				}
			}
			else if (key == 0) {
			setBind:
				if (doomRpg->menuSystem->setBind) {
					DoomRPG_setBind(doomRpg, mouse_Button, state);
				}
			}
		}
		
		if (doomRpg->closeApplet) {
			break;
		}

		if (currentTimeMillis > UpTime) {
			UpTime = currentTimeMillis + 15;
			DoomRPG_loopGame(doomRpg);
		}
	}

#ifdef MIYOO_A30
	/* SDL's audio teardown is unreliable on the A30 after ALSA underruns
	 * (it crashes inside SDL_CloseAudio).  The process exit closes ALSA and
	 * the mali window anyway, so shut down the game with a clean status. */
	closeZipFile(&zipFile);
	_exit(0);
#else
	closeZipFile(&zipFile);
	DoomRPG_FreeAppData(doomRpg);
	SDL_CloseAudio();
	SDL_Close();

	return 0;
#endif
}