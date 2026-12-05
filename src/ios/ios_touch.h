// DR. ROBOTNIK'S RING RACERS - unofficial iOS port
//-----------------------------------------------------------------------------
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  ios_touch.h
/// \brief On-screen touch controls (SDL finger events -> engine input events).

#ifndef __RR_IOS_TOUCH_H__
#define __RR_IOS_TOUCH_H__

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Feed SDL_FINGERDOWN / SDL_FINGERMOTION / SDL_FINGERUP events here.
void TS_HandleFingerEvent(const SDL_TouchFingerEvent *finger, Uint32 type);

/// Releases every control that is held (focus loss, backgrounding).
void TS_ReleaseAll(void);

/// Draws the overlay; call once per frame inside the 2D pass.
void TS_DrawOverlay(void);

#ifdef __cplusplus
}
#endif

#endif
