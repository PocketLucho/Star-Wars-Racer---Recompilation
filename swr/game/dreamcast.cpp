// Star Wars Episode I: Racer (LucasArts, Dreamcast, 2000), from the player's own disc image.
#include "profiles.h"
#include "libretro.h"
#include <SDL_gamecontroller.h>
#include <SDL_scancode.h>
#include <iterator>

namespace {
using namespace vnba::game;

enum { OPT_LANGUAGE };
const char *const kLanguageEs[] = { "El de los menús", "Inglés", "Francés", "Alemán", "Español", "Italiano" };
const char *const kLanguageEn[] = { "As the menus", "English", "French", "German", "Spanish", "Italian" };
constexpr Option kOptions[] = {
	{ "dc_language", "Idioma del juego", "Game language", kLanguageEs, kLanguageEn, 6, 0,
			"El idioma de la consola. Se aplica al reiniciar el juego.", "The console's language. Applies when the game is reset." },
};
void console(DreamcastSettings& s)
{
	static const int code[] = { 0, 1, 3, 2, 4, 5 };	// the console's numbers
	const int o = option(OPT_LANGUAGE);
	s.language = o > 0 ? code[o] : menusInSpanish() ? 4 : 1;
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
	p.discFolder = "dreamcast";
	p.discProduct = "T23001D";
	p.dreamcast = console;
	p.options = kOptions;
	p.optionCount = (int)std::size(kOptions);
	p.controls = kControls;
	p.controlCount = (int)std::size(kControls);
	p.analogSticks = true;
	p.hidden = HideOnline | HideRegion;
	return p;
}
} // namespace

constexpr vnba::game::Profile kDreamcast = make();
