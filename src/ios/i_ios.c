// DR. ROBOTNIK'S RING RACERS - unofficial iOS port
//-----------------------------------------------------------------------------
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  i_ios.c
/// \brief iOS helpers: Documents paths, game data check, app lifecycle.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "SDL.h"

#include "i_ios.h"

static volatile int ios_in_background = 0;

static void StripTrailingSep(char *s)
{
	size_t len = strlen(s);
	while (len > 1 && s[len - 1] == '/')
		s[--len] = '\0';
}

const char *I_iOSDocumentsPath(void)
{
	static char docs[1024] = "";

	if (!docs[0])
	{
		// $HOME is the app's sandbox container on iOS.
		const char *home = getenv("HOME");
		if (!home || !home[0])
			return NULL;
		snprintf(docs, sizeof docs, "%s/Documents", home);
		StripTrailingSep(docs);
	}

	return docs;
}

static int FileExists(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static void WriteReadme(const char *docs)
{
	char path[1100];
	FILE *f;

	snprintf(path, sizeof path, "%s/PUT_GAME_DATA_HERE.txt", docs);
	if (FileExists(path))
		return;

	f = fopen(path, "w");
	if (!f)
		return;
	fputs(
		"Dr. Robotnik's Ring Racers (unofficial iOS port)\n"
		"\n"
		"This app does not include the game data. Download the official, free\n"
		"Ring Racers v2.4 release from\n"
		"  https://github.com/KartKrewDev/RingRacers/releases\n"
		"unzip it, and copy its contents into this folder so it looks like:\n"
		"\n"
		"  Ring Racers/\n"
		"    bios.pk3\n"
		"    data/            (gfx.pk3, maps.pk3, chars.pk3, ... shaders.pk3)\n"
		"    gamecontrollerdb.txt (optional)\n"
		"\n"
		"Add-ons go in the addons/ folder. Your config, saves and logs are\n"
		"stored here too.\n", f);
	fclose(f);
}

void I_iOSPrepareEnvironment(void)
{
	static const char *folders[] = {
		"addons", "logs", "luafiles", "screenshots", "media", "DOWNLOAD", NULL
	};
	const char *docs = I_iOSDocumentsPath();
	char path[1100];
	int i;

	if (!docs)
		return;

	mkdir(docs, 0755); // normally already exists
	for (i = 0; folders[i]; i++)
	{
		snprintf(path, sizeof path, "%s/%s", docs, folders[i]);
		mkdir(path, 0755);
	}
	WriteReadme(docs);

	// Game data (bios.pk3 + data/) lives in Documents.
	setenv("RINGRACERSWADDIR", docs, 1);
	// Run from Documents so relative paths land somewhere writable.
	if (chdir(docs) != 0)
		perror("chdir Documents");

	// Touches are handled by the on-screen controls, not as mouse clicks.
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
	SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
	SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
	SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
	SDL_SetHint(SDL_HINT_AUDIO_CATEGORY, "ambient");
}

void I_iOSCheckGameData(void)
{
	const char *docs = I_iOSDocumentsPath();
	char bios[1100];
	char shaders[1100];

	if (!docs)
		return;

	snprintf(bios, sizeof bios, "%s/bios.pk3", docs);
	snprintf(shaders, sizeof shaders, "%s/data/shaders.pk3", docs);

	if (FileExists(bios) && FileExists(shaders))
		return;

	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
		"Game data needed",
		"Ring Racers needs the official game data, which is free but not included in this app.\n\n"
		"1. Download the Ring Racers v2.4 release zip from github.com/KartKrewDev/RingRacers/releases\n"
		"2. Unzip it in the Files app.\n"
		"3. Copy bios.pk3 and the data folder into On My iPhone > Ring Racers.\n"
		"4. Open the app again.",
		NULL);
	exit(0);
}

static int SDLCALL LifecycleWatch(void *userdata, SDL_Event *event)
{
	(void)userdata;
	switch (event->type)
	{
		case SDL_APP_WILLENTERBACKGROUND:
		case SDL_APP_DIDENTERBACKGROUND:
			ios_in_background = 1;
			break;
		case SDL_APP_WILLENTERFOREGROUND:
		case SDL_APP_DIDENTERFOREGROUND:
			ios_in_background = 0;
			break;
		default:
			break;
	}
	return 1;
}

void I_iOSInstallLifecycleWatch(void)
{
	static int installed = 0;
	if (installed)
		return;
	installed = 1;
	SDL_AddEventWatch(LifecycleWatch, NULL);
}

int I_iOSIsInBackground(void)
{
	return ios_in_background;
}

void I_iOSWaitWhileInBackground(void)
{
	SDL_Event ev;

	if (!ios_in_background)
		return;

	while (ios_in_background)
	{
		// Keep the run loop turning so UIKit can deliver the foreground
		// notification; never touch GL here.
		if (SDL_WaitEventTimeout(&ev, 250))
		{
			if (ev.type == SDL_QUIT)
			{
				ios_in_background = 0;
				SDL_PushEvent(&ev);
				break;
			}
		}
	}
}
