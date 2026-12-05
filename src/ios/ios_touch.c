// DR. ROBOTNIK'S RING RACERS - unofficial iOS port
//-----------------------------------------------------------------------------
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  ios_touch.c
/// \brief On-screen touch controls, written in C on top of SDL finger events.
///
/// Layout idea follows the Ring Racers Android port's Java TouchControlsView
/// (by thegreatbbd94-ux), reimplemented here as an in-engine overlay.
///
/// Every control posts ordinary engine input events on device 0 (keyboard),
/// so the game's default bindings apply and menus work too:
///   left half  : floating analog stick -> ev_gamepad_axis (axis set 0),
///                which the default binds map to steer / menu up-down-left-right
///   GAS   'a'          (gc_a: accelerate, menu confirm)
///   BRAKE 'd'          (gc_x: brake, menu back)
///   DRIFT 's'          (gc_r)
///   ITEM  space        (gc_l)
///   LOOK  left shift   (gc_b: look back, menu back)
///   MENU  escape       (gc_start)
///   KB    toggles the iOS on-screen keyboard (names, chat, console)
/// A physical controller hides the overlay until the screen is touched again.

#include <math.h>
#include <string.h>

#include "SDL.h"

#include "../doomdef.h"
#include "../d_event.h"
#include "../d_main.h"
#include "../i_joy.h"
#include "../keys.h"
#include "../screen.h"
#include "../v_video.h"
#include "../i_video.h"
#include "../font.h"
#include "../hu_stuff.h"

#include "ios_touch.h"

#define TS_MAX_FINGERS 10

typedef enum
{
	TB_GAS,
	TB_BRAKE,
	TB_DRIFT,
	TB_ITEM,
	TB_LOOK,
	TB_MENU,
	TB_KEYBOARD,
	TB_COUNT
} ts_button_e;

typedef struct
{
	const char *label;
	INT32 key;      // engine key code, 0 = special
	float cx, cy;   // centre, fraction of the game screen (w, h)
	float size;     // half side length, fraction of game screen height
	int held;       // number of fingers on it
} ts_button_t;

static ts_button_t buttons[TB_COUNT] = {
	{"GAS",   'a',        0.885f, 0.760f, 0.105f, 0},
	{"BRAKE", 'd',        0.725f, 0.860f, 0.080f, 0},
	{"DRIFT", 's',        0.885f, 0.475f, 0.080f, 0},
	{"ITEM",  KEY_SPACE,  0.725f, 0.600f, 0.080f, 0},
	{"LOOK",  KEY_LSHIFT, 0.580f, 0.860f, 0.065f, 0},
	{"MENU",  KEY_ESCAPE, 0.045f, 0.075f, 0.055f, 0},
	{"KB",    0,          0.130f, 0.075f, 0.055f, 0},
};

typedef enum
{
	TF_NONE,
	TF_STICK,
	TF_BUTTON
} ts_finger_kind_e;

typedef struct
{
	SDL_FingerID id;
	ts_finger_kind_e kind;
	int button;
	int active;
} ts_finger_t;

static ts_finger_t fingers[TS_MAX_FINGERS];

// analog stick (game-screen pixels)
static int stick_active = 0;
static SDL_FingerID stick_finger;
static float stick_ox, stick_oy, stick_x, stick_y;
static INT32 stick_last_x = 0, stick_last_y = 0;

static Uint32 last_touch_ticks = 0;
static int touched_once = 0;

// ---------------------------------------------------------------------------
// coordinate mapping
// ---------------------------------------------------------------------------

// The software backbuffer (vid.width x vid.height) is blitted into the
// drawable (vid.realwidth x vid.realheight) with its aspect preserved
// (see I_FinishUpdate), so mirror that letterboxing here.
static void TouchToGame(float nx, float ny, float *gx, float *gy)
{
	float rw = (float)(vid.realwidth  > 0 ? vid.realwidth  : vid.width);
	float rh = (float)(vid.realheight > 0 ? vid.realheight : vid.height);
	float vw = (float)vid.width, vh = (float)vid.height;
	float scale, ox, oy;

	if (vw <= 0 || vh <= 0)
	{
		*gx = *gy = -1;
		return;
	}

	scale = SDL_min(rw / vw, rh / vh);
	ox = (rw - vw * scale) * 0.5f;
	oy = (rh - vh * scale) * 0.5f;

	*gx = (nx * rw - ox) / scale;
	*gy = (ny * rh - oy) / scale;
}

static float StickRadius(void)
{
	return vid.height * 0.16f;
}

static void ButtonRect(int b, INT32 *x, INT32 *y, INT32 *w, INT32 *h)
{
	float half = buttons[b].size * vid.height;
	*x = (INT32)(buttons[b].cx * vid.width - half);
	*y = (INT32)(buttons[b].cy * vid.height - half);
	*w = *h = (INT32)(half * 2.0f);
}

static int HitButton(float gx, float gy)
{
	int b;
	int best = -1;
	float bestd = 1e9f;

	for (b = 0; b < TB_COUNT; b++)
	{
		// generous hit area: 1.3x the drawn square
		float half = buttons[b].size * vid.height * 1.3f;
		float dx = gx - buttons[b].cx * vid.width;
		float dy = gy - buttons[b].cy * vid.height;
		if (fabsf(dx) <= half && fabsf(dy) <= half)
		{
			float d = dx * dx + dy * dy;
			if (d < bestd)
			{
				bestd = d;
				best = b;
			}
		}
	}
	return best;
}

// ---------------------------------------------------------------------------
// event posting
// ---------------------------------------------------------------------------

static void PostKey(INT32 key, int down)
{
	event_t ev;
	memset(&ev, 0, sizeof ev);
	ev.type = down ? ev_keydown : ev_keyup;
	ev.data1 = key;
	ev.data2 = 0; // not an OS repeat
	ev.device = 0;
	D_PostEvent(&ev);
}

static void PostStick(INT32 x, INT32 y)
{
	event_t ev;

	if (x == stick_last_x && y == stick_last_y)
		return;
	stick_last_x = x;
	stick_last_y = y;

	memset(&ev, 0, sizeof ev);
	ev.type = ev_gamepad_axis;
	ev.data1 = 0; // left analog stick
	ev.data2 = x;
	ev.data3 = y;
	ev.device = 0;
	D_PostEvent(&ev);
}

static void PressButton(int b)
{
	if (b < 0 || b >= TB_COUNT)
		return;

	if (buttons[b].held++ > 0)
		return;

	if (b == TB_KEYBOARD)
	{
		if (SDL_IsTextInputActive())
			SDL_StopTextInput();
		else
			SDL_StartTextInput();
		return;
	}

	PostKey(buttons[b].key, 1);
}

static void ReleaseButton(int b)
{
	if (b < 0 || b >= TB_COUNT || buttons[b].held <= 0)
		return;

	if (--buttons[b].held > 0)
		return;

	if (b != TB_KEYBOARD)
		PostKey(buttons[b].key, 0);
}

static void UpdateStick(void)
{
	float r = StickRadius();
	float dx = (stick_x - stick_ox) / r;
	float dy = (stick_y - stick_oy) / r;
	float len = sqrtf(dx * dx + dy * dy);

	if (len > 1.0f)
	{
		dx /= len;
		dy /= len;
		len = 1.0f;
	}
	if (len < 0.12f) // small dead zone
		dx = dy = 0.0f;

	PostStick((INT32)(dx * JOYAXISRANGE), (INT32)(dy * JOYAXISRANGE));
}

static ts_finger_t *FindFinger(SDL_FingerID id)
{
	int i;
	for (i = 0; i < TS_MAX_FINGERS; i++)
		if (fingers[i].active && fingers[i].id == id)
			return &fingers[i];
	return NULL;
}

static ts_finger_t *NewFinger(SDL_FingerID id)
{
	int i;
	for (i = 0; i < TS_MAX_FINGERS; i++)
	{
		if (!fingers[i].active)
		{
			memset(&fingers[i], 0, sizeof fingers[i]);
			fingers[i].active = 1;
			fingers[i].id = id;
			fingers[i].button = -1;
			return &fingers[i];
		}
	}
	return NULL;
}

void TS_ReleaseAll(void)
{
	int i;

	for (i = 0; i < TS_MAX_FINGERS; i++)
	{
		if (fingers[i].active && fingers[i].kind == TF_BUTTON)
			ReleaseButton(fingers[i].button);
		fingers[i].active = 0;
	}
	for (i = 0; i < TB_COUNT; i++)
	{
		if (buttons[i].held > 0)
		{
			buttons[i].held = 1;
			ReleaseButton(i);
		}
	}
	if (stick_active)
	{
		stick_active = 0;
		PostStick(0, 0);
	}
}

void TS_HandleFingerEvent(const SDL_TouchFingerEvent *finger, Uint32 type)
{
	ts_finger_t *f;
	float gx, gy;

	last_touch_ticks = SDL_GetTicks();
	touched_once = 1;

	TouchToGame(finger->x, finger->y, &gx, &gy);

	switch (type)
	{
		case SDL_FINGERDOWN:
		{
			int b = HitButton(gx, gy);

			f = NewFinger(finger->fingerId);
			if (!f)
				return;

			if (b >= 0)
			{
				f->kind = TF_BUTTON;
				f->button = b;
				PressButton(b);
			}
			else if (gx < vid.width * 0.5f && !stick_active)
			{
				f->kind = TF_STICK;
				stick_active = 1;
				stick_finger = finger->fingerId;
				stick_ox = stick_x = gx;
				stick_oy = stick_y = gy;
				UpdateStick();
			}
			else
			{
				f->kind = TF_NONE;
			}
			break;
		}

		case SDL_FINGERMOTION:
			f = FindFinger(finger->fingerId);
			if (!f)
				return;

			if (f->kind == TF_STICK && stick_active && stick_finger == finger->fingerId)
			{
				stick_x = gx;
				stick_y = gy;
				UpdateStick();
			}
			else if (f->kind == TF_BUTTON || f->kind == TF_NONE)
			{
				// Slide between action buttons (e.g. GAS -> DRIFT) without lifting.
				int b = HitButton(gx, gy);
				if (b == TB_MENU || b == TB_KEYBOARD)
					b = -1; // never toggled by sliding
				if (f->kind == TF_BUTTON && (f->button == TB_MENU || f->button == TB_KEYBOARD))
					break;
				if (b != f->button)
				{
					if (f->kind == TF_BUTTON)
						ReleaseButton(f->button);
					f->button = b;
					f->kind = (b >= 0) ? TF_BUTTON : TF_NONE;
					if (b >= 0)
						PressButton(b);
				}
			}
			break;

		case SDL_FINGERUP:
			f = FindFinger(finger->fingerId);
			if (!f)
				return;

			if (f->kind == TF_STICK && stick_active && stick_finger == finger->fingerId)
			{
				stick_active = 0;
				PostStick(0, 0);
			}
			else if (f->kind == TF_BUTTON)
			{
				ReleaseButton(f->button);
			}
			f->active = 0;
			break;

		default:
			break;
	}
}

// ---------------------------------------------------------------------------
// drawing
// ---------------------------------------------------------------------------

#define TS_COL_BG     31  // black
#define TS_COL_HELD   0   // white
#define TS_COL_EDGE   0

static int FontReady(void)
{
	return fontv[HU_FONT].font != NULL && fontv[HU_FONT].font[0] != NULL;
}

static void DrawBox(INT32 x, INT32 y, INT32 w, INT32 h, int held)
{
	INT32 edge = SDL_max(1, vid.dupx);
	INT32 flags = V_NOSCALESTART;

	V_DrawFill(x, y, w, h, flags | (held ? V_60TRANS : V_80TRANS) | (held ? TS_COL_HELD : TS_COL_BG));
	// outline
	V_DrawFill(x, y, w, edge, flags | V_TRANSLUCENT | TS_COL_EDGE);
	V_DrawFill(x, y + h - edge, w, edge, flags | V_TRANSLUCENT | TS_COL_EDGE);
	V_DrawFill(x, y, edge, h, flags | V_TRANSLUCENT | TS_COL_EDGE);
	V_DrawFill(x + w - edge, y, edge, h, flags | V_TRANSLUCENT | TS_COL_EDGE);
}

static int ShouldDraw(void)
{
	if (rendermode == render_none || vid.width <= 0 || vid.height <= 0)
		return 0;

	// Hide while a physical controller is in use, until the screen is touched.
	if (SDL_NumJoysticks() > 0)
	{
		if (!touched_once)
			return 0;
		if (SDL_GetTicks() - last_touch_ticks > 8000)
			return 0;
	}
	return 1;
}

void TS_DrawOverlay(void)
{
	int b;

	if (!ShouldDraw())
		return;

	for (b = 0; b < TB_COUNT; b++)
	{
		INT32 x, y, w, h;
		ButtonRect(b, &x, &y, &w, &h);
		DrawBox(x, y, w, h, buttons[b].held > 0 || (b == TB_KEYBOARD && SDL_IsTextInputActive()));

		if (FontReady())
		{
			INT32 tw = V_StringWidth(buttons[b].label, V_NOSCALESTART);
			INT32 th = 8 * vid.dupy;
			V_DrawString(x + (w - tw) / 2, y + (h - th) / 2, V_NOSCALESTART, buttons[b].label);
		}
	}

	// analog stick: base ring + knob while held, a faint hint otherwise
	{
		float r = StickRadius();
		INT32 knob = (INT32)(r * 0.45f);

		if (stick_active)
		{
			float dx = stick_x - stick_ox, dy = stick_y - stick_oy;
			float len = sqrtf(dx * dx + dy * dy);
			if (len > r)
			{
				dx = dx / len * r;
				dy = dy / len * r;
			}
			DrawBox((INT32)(stick_ox - r), (INT32)(stick_oy - r), (INT32)(r * 2), (INT32)(r * 2), 0);
			DrawBox((INT32)(stick_ox + dx - knob), (INT32)(stick_oy + dy - knob), knob * 2, knob * 2, 1);
		}
		else
		{
			float hx = vid.width * 0.16f, hy = vid.height * 0.72f;
			DrawBox((INT32)(hx - r), (INT32)(hy - r), (INT32)(r * 2), (INT32)(r * 2), 0);
			if (FontReady())
			{
				const char *hint = "STEER";
				INT32 tw = V_StringWidth(hint, V_NOSCALESTART);
				V_DrawString((INT32)(hx - tw / 2), (INT32)(hy - 4 * vid.dupy), V_NOSCALESTART, hint);
			}
		}
	}
}
