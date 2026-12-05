// DR. ROBOTNIK'S RING RACERS - unofficial iOS port
//-----------------------------------------------------------------------------
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  ios_main.c
/// \brief iOS entry point.
///
/// Ring Racers' real main lives in sdl/i_main.cpp and is compiled as SDL_main
/// (FORCESDLMAIN) on iOS. UIKit has to own the process entry point, so this
/// file provides main() and hands control to SDL, like SDL2main's
/// src/main/uikit/SDL_uikit_main.c does.

#define SDL_MAIN_HANDLED
#include "SDL.h"
#include "SDL_main.h"
#include "SDL_system.h"

#include "i_ios.h"

extern int SDL_main(int argc, char *argv[]);

int main(int argc, char *argv[]);
int main(int argc, char *argv[])
{
	// Point the engine at Documents for game data and user files before
	// anything else runs (RINGRACERSWADDIR is read by I_LocateWad).
	I_iOSPrepareEnvironment();
	return SDL_UIKitRunApp(argc, argv, SDL_main);
}
