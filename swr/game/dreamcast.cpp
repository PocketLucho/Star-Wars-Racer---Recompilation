// Star Wars Episode I: Racer (LucasArts, Dreamcast, 2000), from the player's own disc image.
#include "profiles.h"
#include "libretro.h"
#include <SDL_gamecontroller.h>
#include <SDL_scancode.h>
#include "hw/pvr/ta_ctx.h"
#include "hw/sh4/sh4_if.h"
#include "hw/sh4/sh4_mem.h"
#include "hw/sh4/sh4_sched.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <iterator>

extern void (*vnba_poly_hook)(Vertex *v, u32 count, u32 listType, PolyParam *pp);
extern u32 aot_hook_pc, aot_hook_pc2;	// runHook runs after the block at that address (0xFFFFFFFF: none)

namespace {
using namespace vnba::game;

// ---- widescreen
// The camera function at 8C0872B4 (r14 = camera) works out the frustum from the horizontal field of view
// (+0x134) and the viewport's aspect, kept at @(0x28,r15): first the vertical angle, then top = near * tan, then
// right = top * aspect. The hook runs between the two and widens the aspect by 4/3: more world at the sides,
// the same height. The picture is shown 16:9 only while that camera is in use (the videos are 4:3).
constexpr u32 kCameraBlock = 0x8C087336;
std::atomic<u64> cameraAt { 0 };	// when a full-screen camera was last set up

bool wideNow();
// The 2D on top of that view (markers, map, texts: flat strips at 1/w = 2) keeps its proportions in the middle
// 4:3; the bands and fades that cross the whole screen still do.
void polygon(Vertex *v, u32 count, u32, PolyParam *)
{
	if (!wideNow())
		return;
	float x0 = v[0].x, x1 = x0;
	for (u32 i = 0; i < count; i++) {
		if (v[i].z != 2.f)
			return;
		x0 = std::min(x0, v[i].x);
		x1 = std::max(x1, v[i].x);
	}
	if (x1 - x0 >= 600.f)
		return;
	for (u32 i = 0; i < count; i++)
		v[i].x = 320.f + (v[i].x - 320.f) * 0.75f;
}
void patches(Widescreen mode)
{
	vnba_poly_hook = mode == Widescreen::Off ? nullptr : polygon;
	aot_hook_pc = mode == Widescreen::Off ? 0xFFFFFFFF : kCameraBlock;
	cameraAt = 0;
}
float readFloat(u32 a) { u32 v = ReadMem32_nommu(a); float f; memcpy(&f, &v, 4); return f; }
void hook(uint32_t pc, Sh4Context *ctx)
{
	if (pc != kCameraBlock || ReadMem32_nommu(0x8C0872B4) != 0xFFEBFFFB || ReadMem32_nommu(0x8C0874C8) != 0x138)
		return;	// not that code
	const u32 cam = ctx->r[14], aspectAt = ctx->r[15] + 0x28;
	if ((cam & 0x1F000000) != 0x0C000000 || (aspectAt & 0x1F000000) != 0x0C000000)
		return;
	const int w = (int)ReadMem32_nommu(cam + 40) - (int)ReadMem32_nommu(cam + 32), h = (int)ReadMem32_nommu(cam + 44) - (int)ReadMem32_nommu(cam + 36);
	const float aspect = readFloat(aspectAt);
	if (w < 560 || h < 400 || !(aspect > 0.5f && aspect < 3.f))
		return;	// a small view (the map, a mirror)
	const float wide = aspect * (4.f / 3.f);
	u32 v;
	memcpy(&v, &wide, 4);
	WriteMem32_nommu(aspectAt, v);
	cameraAt = sh4_sched_now64();
}
bool wideNow()
{
	const u64 at = cameraAt, now = sh4_sched_now64();
	return at != 0 && (now < at || now - at < 20 * 3333333ull);	// a third of a second
}

constexpr Control kControls[] = {
	{ "d_a", "A", "A", RETRO_DEVICE_ID_JOYPAD_B, SDL_SCANCODE_Z, SDL_CONTROLLER_BUTTON_A },
	{ "d_b", "B", "B", RETRO_DEVICE_ID_JOYPAD_A, SDL_SCANCODE_X, SDL_CONTROLLER_BUTTON_B },
	{ "d_x", "X", "X", RETRO_DEVICE_ID_JOYPAD_Y, SDL_SCANCODE_C, SDL_CONTROLLER_BUTTON_X },
	{ "d_y", "Y", "Y", RETRO_DEVICE_ID_JOYPAD_X, SDL_SCANCODE_V, SDL_CONTROLLER_BUTTON_Y },
	{ "d_l", "Gatillo L", "L trigger", RETRO_DEVICE_ID_JOYPAD_L2, SDL_SCANCODE_A, 100 + SDL_CONTROLLER_AXIS_TRIGGERLEFT },
	{ "d_r", "Gatillo R", "R trigger", RETRO_DEVICE_ID_JOYPAD_R2, SDL_SCANCODE_S, 100 + SDL_CONTROLLER_AXIS_TRIGGERRIGHT },
	{ "d_start", "Start", "Start", RETRO_DEVICE_ID_JOYPAD_START, SDL_SCANCODE_RETURN, SDL_CONTROLLER_BUTTON_START },
	{ "d_up", "Arriba", "Up", RETRO_DEVICE_ID_JOYPAD_UP, SDL_SCANCODE_UP, SDL_CONTROLLER_BUTTON_DPAD_UP },
	{ "d_down", "Abajo", "Down", RETRO_DEVICE_ID_JOYPAD_DOWN, SDL_SCANCODE_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
	{ "d_left", "Izquierda", "Left", RETRO_DEVICE_ID_JOYPAD_LEFT, SDL_SCANCODE_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
	{ "d_right", "Derecha", "Right", RETRO_DEVICE_ID_JOYPAD_RIGHT, SDL_SCANCODE_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
};

constexpr Profile make()
{
	Profile p {};
	commonProfile(p);
	p.id = "swrdc";
	p.menuTitle[0] = "STAR WARS";
	p.menuTitle[1] = "EPISODE I RACER";
	p.titleSubtitle = "LucasArts, 2000";
	p.boardName = "SEGA DREAMCAST";
	p.romZip = "dreamcast/*.chd";
	p.biosZip = "";
	p.entry = p.progStart = 0x0C010000;
	p.progEnd = 0x0C109200;
	p.board = Board::Dreamcast;
	p.codeSegment = 0x80000000;
	p.fpscrDefault = 0x00040000;	// it rounds to nearest (RM=0), unlike NAOMI games
	p.discFolder = "dreamcast";
	p.discProduct = "T23001D";
	p.controls = kControls;
	p.controlCount = (int)std::size(kControls);
	p.analogSticks = true;
	p.widescreen = true;
	p.applyPatches = patches;
	p.runHook = hook;
	p.wideNow = wideNow;
	p.hidden = HideOnline | HideRegion;
	return p;
}
} // namespace

constexpr vnba::game::Profile kDreamcast = make();
