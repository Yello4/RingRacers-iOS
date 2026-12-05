// DR. ROBOTNIK'S RING RACERS - unofficial iOS port
//-----------------------------------------------------------------------------
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  i_ios.h
/// \brief iOS helpers: Documents paths, game data check, app lifecycle.

#ifndef __RR_I_IOS_H__
#define __RR_I_IOS_H__

#ifdef __cplusplus
extern "C" {
#endif

/// Absolute path of the app's Documents folder ("On My iPhone > Ring Racers"
/// in the Files app), without a trailing separator. NULL if unknown.
const char *I_iOSDocumentsPath(void);

/// Called from main() before UIKit starts: creates Documents/addons etc. and
/// sets RINGRACERSWADDIR so the engine finds bios.pk3 + data/ in Documents.
void I_iOSPrepareEnvironment(void);

/// Called at the top of SDL_main. If bios.pk3 is missing from Documents,
/// shows an explanation (where to get the official assets, how to copy them
/// in with the Files app) and quits. Returns only if the data looks present.
void I_iOSCheckGameData(void);

/// Installs an SDL event watch that tracks background/foreground. While the
/// app is in the background no OpenGL ES call may be made (iOS kills the app).
void I_iOSInstallLifecycleWatch(void);

/// Non-zero while iOS has the app in the background.
int I_iOSIsInBackground(void);

/// Blocks (pumping events) until the app returns to the foreground.
void I_iOSWaitWhileInBackground(void);

#ifdef __cplusplus
}
#endif

#endif
