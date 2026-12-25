// Star Wars Racer Arcade (Sega Hikaru) as a board of the common base (vnba/game/vnba_machine.h): the
// program runs this engine through the same calls as the base's runtime, so the window, the menus, the
// controls, the graphics options, the sound output, the save states and the updater are the base's.
#include "vnba/game/vnba_machine.h"
#include "vnba/game/vnba_game.h"
#include "vnba/render/vnba_vk_api.h"
#ifdef _WIN32
#include <windows.h>
#include "vnba/render/vnba_d3d11_api.h"
#endif
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "machine.h"
#include "render.h"
extern "C" {
#include "emu_core.h"
#include "gpu.h"
#include "gfx_out.h"
#include "mie.h"
extern int g_aica_volume[2];	// hikaru.c: effects, music (percent)
int blockgen_run(const char *out, const char *seeds, const unsigned char *ram0, const unsigned char *ram1, unsigned size);
}

namespace {

retro_environment_t env;
retro_video_refresh_t video;
retro_audio_sample_batch_t audio;
retro_input_state_t input;
retro_hw_render_callback hw {};

const Renderer *renderer;		// null while generating
RenderCfg cfg { 1.f, 0, 1 };
bool vulkan, d3d11;
int error;						// why load failed
std::string rootDir;			// the program's folder
std::vector<unsigned char> powerOn;	// the machine before its first cycle: "reset" goes back to it
std::vector<unsigned char> saved;	// the state retro_serialize_size measured
uint32_t audioRead;
int frames;
bool coinHeld;
float lever[2], steer;
bool cheatWas[2];

// ---------------------------------------------------------------- files (UTF-8 paths)
FILE *openFile(const std::string& path, const char *mode)
{
#ifdef _WIN32
	wchar_t w[2048], m[8];
	if (!MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, w, 2048) || !MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 8)) return nullptr;
	return _wfopen(w, m);
#else
	return fopen(path.c_str(), mode);
#endif
}
bool fileExists(const std::string& p) { FILE *f = openFile(p, "rb"); if (f) fclose(f); return f != nullptr; }

// the cabinet's memory: settings, records, bookkeeping (data/swracer.nv; older versions kept it next to the program)
bool loadNv()
{
	for (const char *n : { "/data/swracer.nv", "/swracer.nv" })
		if (FILE *f = openFile(rootDir + n, "rb")) {
			const int r = emu_nv_read(f);
			fclose(f);
			if (r == 0) return true;
		}
	return false;	// a new cabinet
}
void saveNv()
{
	const std::string path = rootDir + "/data/swracer.nv", tmp = path + ".tmp";
	FILE *f = openFile(tmp, "wb");
	if (!f) return;
	const bool ok = emu_nv_write(f) == 0;
	if (fclose(f) != 0 || !ok) return;
#ifdef _WIN32
	wchar_t a[2048], b[2048];
	if (MultiByteToWideChar(CP_UTF8, 0, tmp.c_str(), -1, a, 2048) && MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, b, 2048))
		MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING);
#else
	rename(tmp.c_str(), path.c_str());
#endif
}

// ---------------------------------------------------------------- options
const char *variable(const char *key)
{
	retro_variable v { key, nullptr };
	return env(RETRO_ENVIRONMENT_GET_VARIABLE, &v) ? v.value : nullptr;
}
RenderCfg wantedCfg()
{
	RenderCfg c { 1.f, 0, 1 };
	int w = 0, h = 0;
	if (const char *v = variable("reicast_internal_resolution"); v && sscanf(v, "%dx%d", &w, &h) == 2)
		c.scale = std::clamp(h / 480.f, 1.f, 8.f);
	if (const char *v = variable("reicast_widescreen_hack")) c.wide = !strcmp(v, "enabled");
	c.msaa = 1 << std::clamp(vnba::game::option(OPT_MSAA), 0, 3);
	return c;
}
void avInfo(retro_system_av_info *av)
{
	memset(av, 0, sizeof(*av));
	av->geometry.base_width = 640; av->geometry.base_height = 480;
	av->geometry.max_width = render_w(&cfg); av->geometry.max_height = render_h(&cfg);
	av->geometry.aspect_ratio = cfg.wide ? 16.f / 9.f : 4.f / 3.f;
	av->timing.fps = 200000000.0 / 3333333.0;
	av->timing.sample_rate = 44100;
}
// the picture's size changed: the program makes room for it (OpenGL)
void announceSize()
{
	retro_system_av_info av;
	avInfo(&av);
	env(RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO, &av);
}
void applyOptions()
{
	const RenderCfg c = wantedCfg();
	if (renderer && (c.scale != cfg.scale || c.wide != cfg.wide || c.msaa != cfg.msaa)) {
		const RenderCfg old = cfg;
		cfg = c;
		announceSize();
		if (renderer->configure(&cfg) != 0) {	// no memory for it: back to what worked
			fprintf(stderr, "hikaru: %dx%d (MSAA %d) could not be set up\n", render_w(&c), render_h(&c), c.msaa);
			cfg = old;
			renderer->configure(&cfg);
		}
	}
	g_gfx_xscale = cfg.wide ? 0.75f : 1.0f;
	static const int volume[] = { 0, 25, 50, 75, 100, 125, 150, 175, 200 };
	g_aica_volume[1] = volume[std::clamp(vnba::game::option(OPT_MUSIC), 0, 8)];
	g_aica_volume[0] = volume[std::clamp(vnba::game::option(OPT_EFFECTS), 0, 8)];
}

// ---------------------------------------------------------------- picture
void drawFrame(const CpState *cp, const uint8_t *texram, int *dirty, uint64_t)
{
	static GfxFrame gf;
	static uint16_t layers[640 * 960];
	if (*dirty) { renderer->texram(texram); *dirty = 0; }
	gfx_build(&gf, cp);
	const uint32_t ena = (uint32_t)gpu_layers(layers);
	renderer->layers(layers, ena, (uint32_t)gpu_layers_direct());
	renderer->draw(&gf);
}

// ---------------------------------------------------------------- controls
bool pressed(int control) { return input(0, RETRO_DEVICE_JOYPAD, 0, control) != 0; }
float stick(unsigned index, unsigned id) { return std::clamp(input(0, RETRO_DEVICE_ANALOG, index, id) / 32767.f, -1.f, 1.f); }

// The cabinet has two throttle levers (steering = one pushed further than the other) and the BOOST button.
void readControls()
{
	// keys move the levers little by little, and they stay where they are left
	const float d = 0.006f * (vnba::game::option(OPT_LEVER_SPEED) + 1);
	const bool up = pressed(IN_BOTH_UP), down = pressed(IN_BOTH_DOWN);
	lever[0] += d * ((up || pressed(IN_LEFT_UP)) - (down || pressed(IN_LEFT_DOWN)));
	lever[1] += d * ((up || pressed(IN_RIGHT_UP)) - (down || pressed(IN_RIGHT_DOWN)));
	for (float& l : lever) l = std::clamp(l, 0.f, 1.f);
	float turn = (float)pressed(IN_STEER_RIGHT) - (float)pressed(IN_STEER_LEFT);
	// the gamepad: each stick a lever, or the triggers are the levers and the left stick steers
	float padL = 0, padR = 0;
	if (vnba::game::option(OPT_GAMEPAD) == 0) {
		padL = std::max(0.f, -stick(RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y));
		padR = std::max(0.f, -stick(RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y));
	}
	else {
		padL = std::max(0.f, stick(RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_L2));
		padR = std::max(0.f, stick(RETRO_DEVICE_INDEX_ANALOG_BUTTON, RETRO_DEVICE_ID_JOYPAD_R2));
		if (const float x = stick(RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X); x != 0) turn = x;
	}
	steer += (turn - steer) * 0.25f;
	const float l = std::max(lever[0], padL) - std::max(0.f, -steer) * 0.5f, r = std::max(lever[1], padR) - std::max(0.f, steer) * 0.5f;
	// 0x4000 = pushed all the way forward (full throttle), 0xC000 = all the way back: the range the game's
	// own calibration starts with. Left further than right turns right.
	g_input.analog[0] = (uint16_t)(0xc000 - std::max(0.f, l) * 0x8000);
	g_input.analog[1] = (uint16_t)(0xc000 - std::max(0.f, r) * 0x8000);

	uint16_t p = 0;
	if (pressed(IN_START)) p |= 0x8000;
	if (pressed(IN_SERVICE)) p |= 0x4000;
	if (pressed(IN_BOOST)) p |= 0x0200;
	if (pressed(IN_SELECT_PREV) || pressed(IN_STEER_LEFT)) p |= 0x0400;
	if (pressed(IN_SELECT_NEXT) || pressed(IN_STEER_RIGHT)) p |= 0x0800;
	g_input.p[0] = p;
	g_input.test = pressed(IN_TEST);
	g_input.tilt = 0;
	g_input.service = pressed(IN_SERVICE);
	const bool coin = pressed(IN_COIN);
	if (coin && !coinHeld) g_input.coins[0]++;
	coinHeld = coin;
}

// the hidden pilots: kept in the cabinet's memory once the game has written it
void applyCheats()
{
	for (int i = 0; i < 2; i++) {
		const bool on = vnba::game::cheat(i);
		if (on && !emu_unlocked(i)) emu_unlock(i, 1);
		else if (!on && cheatWas[i]) emu_unlock(i, 0);
		cheatWas[i] = on;
	}
}

void applyRegion()
{
	const int r = vnba::game::option(OPT_REGION);	// 0: as the cabinet's memory has it
	if (r > 0 && r - 1 != emu_region()) emu_set_region(r - 1);
}

// ---------------------------------------------------------------- the builder: writes the C++ of the game's code
[[noreturn]] void generate(const char *dir)
{
	const char *seeds = getenv("VNBA_AOT_STATIC");
	for (int f = 0; f < 3000 && emu_run_frame() >= 0; f++)
		if (f % 300 == 0) printf("  %d %%\n", f / 30), fflush(stdout);
	const int n = blockgen_run(dir, seeds ? seeds : "builder/seeds.txt", emu_ram(0), emu_ram(1), 0x2000000);
	fflush(stdout);
	std::_Exit(n > 0 ? 0 : 1);
}

// ================================================================ the table
void setEnvironment(retro_environment_t cb)
{
	env = cb;
	hw.context_type = RETRO_HW_CONTEXT_OPENGL_CORE;
	hw.version_major = 4; hw.version_minor = 3;
	hw.bottom_left_origin = false;	// row 0 is the top of the picture
	env(RETRO_ENVIRONMENT_SET_HW_RENDER, &hw);
}

bool loadGame(const retro_game_info *info)
{
	const char *dir = nullptr;
	env(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &dir);
	rootDir = std::string(dir ? dir : "data") + "/..";
	const bool generating = getenv("VNBA_GENERATE") != nullptr;
#ifdef _WIN32
	const std::string module = rootDir + "/" + vnba::game::profile().id + "_game.dll";
#else
	const std::string module = rootDir + "/lib" + vnba::game::profile().id + "_game.so";
#endif
	static std::string rom;
	rom = info->path;
	EmuConfig c {};
	c.rom = rom.c_str();
	c.hleboot = 1; c.idle_skip = 1; c.stop_cpu = -1; c.prof_cpu = -1;
	c.aot = !generating;
	if (!generating && fileExists(module)) c.module = module.c_str();
	error = emu_init(&c);
	if (error) return false;
	if (generating) return true;
	if (!loadNv()) emu_set_region(2);	// a new cabinet: Export (texts in English) instead of Japan
	applyRegion();
	unsigned char *p = nullptr;
	size_t n = 0;
	if (emu_state_save(&p, &n) == 0) { powerOn.assign(p, p + n); free(p); }

	cfg = wantedCfg();
	if (vulkan) renderer = &render_vk;
#ifdef _WIN32
	else if (d3d11) renderer = &render_d3d11;
#endif
	else {
		renderer = &render_gl;
		// (the program's callbacks came back with SET_HW_RENDER)
		static retro_hw_get_proc_address_t proc;
		static retro_hw_get_current_framebuffer_t fb;
		proc = hw.get_proc_address; fb = hw.get_current_framebuffer;
		render_gl_host([](const char *s) { return (void *)proc(s); }, [] { return (uintptr_t)fb(); });
		announceSize();
	}
	if (renderer->start(&cfg) != 0) { error = -10; renderer = nullptr; return false; }
	g_gfx_out = drawFrame;
	applyOptions();
	return true;
}

void unloadGame()
{
	if (getenv("VNBA_GENERATE")) return;
	if (emu_nv_dirty()) saveNv();
	g_gfx_out = nullptr;
	if (renderer) renderer->stop();
	renderer = nullptr;
}

void run()
{
	if (const char *dir = getenv("VNBA_GENERATE")) generate(dir);
	applyOptions();
	readControls();
	applyCheats();
	emu_clear_solenoid_error();
	emu_run_frame();
	if (renderer) {
		int w, h;
		renderer->size(&w, &h);
		video(RETRO_HW_FRAME_BUFFER_VALID, w, h, 0);
	}
	// the samples of this frame (44.1 kHz ring)
	static int16_t buf[4096 * 2];
	uint32_t n = std::min<uint32_t>(g_aud_w - audioRead, 4096);
	audioRead = g_aud_w - n;
	for (uint32_t i = 0; i < n; i++)
		memcpy(&buf[i * 2], &g_aud[((audioRead + i) % AUD_N) * 2], 4);
	audioRead += n;
	if (n) audio(buf, n);
	if (++frames % 300 == 0 && emu_nv_dirty()) saveNv();
}

void reset()
{
	if (powerOn.empty()) return;
	emu_nv_keep(0);
	emu_state_load(powerOn.data(), powerOn.size());
	emu_nv_keep(1);
	applyRegion();
	lever[0] = lever[1] = steer = 0;
}

size_t serializeSize()
{
	unsigned char *p = nullptr;
	size_t n = 0;
	saved.clear();
	if (emu_state_save(&p, &n) == 0) { saved.assign(p, p + n); free(p); }
	return saved.size();
}
bool serialize(void *data, size_t size)
{
	if (saved.empty() || size < saved.size()) return false;
	memcpy(data, saved.data(), saved.size());
	std::vector<unsigned char>().swap(saved);
	return true;
}
bool unserialize(const void *data, size_t size)
{
	// the records and settings of the cabinet are not part of the player's position in the game
	emu_nv_keep(0);
	const int r = emu_state_load((const unsigned char *)data, size);
	if (r == -3) reset();	// damaged: start again
	else if (r == 0) emu_nv_keep(1);
	return r == 0;
}
size_t blockCount() { return (size_t)std::max(0, emu_block_count()); }

const char *loadError(bool es)
{
	switch (error) {
	case HIKARU_ERR_ROM: return es ? "No se puede abrir roms/podrace.zip." : "roms/podrace.zip could not be opened.";
	case HIKARU_ERR_BIOS: return es ? "Falta la BIOS de Hikaru (epr-23400a.ic94). Copia hikaru.zip junto a podrace.zip, en la carpeta 'roms'."
			: "The Hikaru BIOS is missing (epr-23400a.ic94). Copy hikaru.zip next to podrace.zip, in the 'roms' folder.";
	case HIKARU_ERR_GAME: return es ? "roms/podrace.zip no tiene el programa del juego (epr-23174.ic29 y epr-23175.ic30)."
			: "roms/podrace.zip does not have the game's program (epr-23174.ic29 and epr-23175.ic30).";
	default: return es ? "No se han podido iniciar los gráficos (hace falta OpenGL 4.3)." : "The graphics could not be started (OpenGL 4.3 is needed).";
	}
}

// ---- the other graphics options
void vkSetHost(const VnbaVkHost *h)
{
	vulkan = h != nullptr;
	if (h) render_vk_host((void *)h->fn->vkGetInstanceProcAddr, (void *)h->instance, (void *)h->gpu, (void *)h->device, (void *)h->queue, h->queueFamily);
	else if (renderer == &render_vk) { renderer->stop(); renderer = nullptr; g_gfx_out = nullptr; }
}
void pictureSize(uint32_t *iw, uint32_t *ih, uint32_t *w, uint32_t *h)
{
	int a = 0, b = 0;
	if (renderer) renderer->size(&a, &b);
	*iw = *w = (uint32_t)a; *ih = *h = (uint32_t)b;
}
void *vkFrame(uint32_t *iw, uint32_t *ih, uint32_t *w, uint32_t *h) { pictureSize(iw, ih, w, h); return renderer ? render_vk_view() : nullptr; }
#ifdef _WIN32
void d3dSetHost(const VnbaD3D11Host *h)
{
	d3d11 = h != nullptr;
	if (h) render_d3d11_host(h->device, h->context, (void *)h->compile);
	else if (renderer == &render_d3d11) { renderer->stop(); renderer = nullptr; g_gfx_out = nullptr; }
}
bool d3dPrepare(char *err, int n) { return render_d3d11_prepare(err, n) == 0; }
void *d3dFrame(uint32_t *iw, uint32_t *ih, uint32_t *w, uint32_t *h) { pictureSize(iw, ih, w, h); return renderer ? render_d3d11_view() : nullptr; }
#endif

} // namespace

extern const vnba::game::Machine kHikaruMachine = {
	setEnvironment,
	[](retro_video_refresh_t cb) { video = cb; },
	[](retro_audio_sample_batch_t cb) { audio = cb; },
	[](retro_input_state_t cb) { input = cb; },
	loadGame, unloadGame, run, reset, avInfo,
	serializeSize, serialize, unserialize, blockCount, loadError,
	vkSetHost, vkFrame,
#ifdef _WIN32
	d3dSetHost, d3dPrepare, d3dFrame,
#endif
};
