// Star Wars Racer Arcade (Sega / LucasArts, 2000). A Sega Hikaru game: the machine is the engine in
// emu/, driven by the base through emu/machine.cpp.
#include "profiles.h"
#include "machine.h"
#include <SDL_gamecontroller.h>
#include <SDL_scancode.h>
#include <iterator>

extern const vnba::game::Machine kHikaruMachine;

namespace {
using namespace vnba::game;

// in the order of emu/machine.h (OPT_*)
const char *const kMsaaEs[] = { "No", "2x", "4x", "8x" }, *const kMsaaEn[] = { "Off", "2x", "4x", "8x" };
const char *const kPadEs[] = { "Sticks: una palanca cada uno", "Gatillos + stick izquierdo" };
const char *const kPadEn[] = { "Sticks: one lever each", "Triggers + left stick" };
const char *const kSpeed[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };
const char *const kVolume[] = { "0 %", "25 %", "50 %", "75 %", "100 %", "125 %", "150 %", "175 %", "200 %" };
const char *const kRegionEs[] = { "La de la máquina", "Japón", "EE. UU.", "Exportación (Europa)", "Australia", "Corea" };
const char *const kRegionEn[] = { "As the cabinet has it", "Japan", "USA", "Export (Europe)", "Australia", "Korea" };
constexpr Option kOptions[] = {
	{ "arc_msaa", "Suavizado de bordes (MSAA)", "Antialiasing (MSAA)", kMsaaEs, kMsaaEn, 4, 0,
			"Suaviza los bordes del 3D. Cuesta más tarjeta gráfica que FXAA.", "Smooths the edges of the 3D. Harder on the graphics card than FXAA." },
	{ "arc_pad", "Mando", "Gamepad", kPadEs, kPadEn, 2, 0,
			"Las dos palancas del mueble: hacia delante acelera; una más que la otra gira.", "The cabinet's two levers: forward is throttle; one further than the other turns." },
	{ "arc_lever", "Velocidad de las palancas (teclas)", "Lever speed (keys)", kSpeed, kSpeed, 10, 3,
			"Lo deprisa que se mueven las palancas con el teclado.", "How fast the levers move with the keyboard." },
	{ "arc_music", "Volumen de la música", "Music volume", kVolume, kVolume, 9, 4, nullptr, nullptr },
	{ "arc_sfx", "Volumen de los efectos", "Effects volume", kVolume, kVolume, 9, 4, nullptr, nullptr },
	{ "arc_region", "País de la máquina", "Cabinet country", kRegionEs, kRegionEn, 6, 0,
			"Se aplica al reiniciar el juego.", "Applies when the game is reset." },
};

constexpr Control kControls[] = {
	{ "a_up", "Las dos palancas: adelante", "Both levers forward", IN_BOTH_UP, SDL_SCANCODE_UP, SDL_CONTROLLER_BUTTON_DPAD_UP },
	{ "a_down", "Las dos palancas: atrás", "Both levers back", IN_BOTH_DOWN, SDL_SCANCODE_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
	{ "a_left", "Girar a la izquierda", "Turn left", IN_STEER_LEFT, SDL_SCANCODE_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
	{ "a_right", "Girar a la derecha", "Turn right", IN_STEER_RIGHT, SDL_SCANCODE_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
	{ "a_boost", "Turbo (BOOST)", "BOOST", IN_BOOST, SDL_SCANCODE_SPACE, SDL_CONTROLLER_BUTTON_A },
	{ "a_start", "Start", "Start", IN_START, SDL_SCANCODE_RETURN, SDL_CONTROLLER_BUTTON_START },
	{ "a_coin", "Moneda", "Coin", IN_COIN, SDL_SCANCODE_5, SDL_CONTROLLER_BUTTON_BACK },
	{ "a_prev", "Elegir: anterior", "Select: previous", IN_SELECT_PREV, SDL_SCANCODE_Q, SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
	{ "a_next", "Elegir: siguiente", "Select: next", IN_SELECT_NEXT, SDL_SCANCODE_W, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
	{ "a_lup", "Palanca izquierda: adelante", "Left lever forward", IN_LEFT_UP, SDL_SCANCODE_A, -1 },
	{ "a_ldown", "Palanca izquierda: atrás", "Left lever back", IN_LEFT_DOWN, SDL_SCANCODE_Z, -1 },
	{ "a_rup", "Palanca derecha: adelante", "Right lever forward", IN_RIGHT_UP, SDL_SCANCODE_K, -1 },
	{ "a_rdown", "Palanca derecha: atrás", "Right lever back", IN_RIGHT_DOWN, SDL_SCANCODE_M, -1 },
	{ "a_test", "Test", "Test", IN_TEST, SDL_SCANCODE_F2, -1 },
	{ "a_service", "Servicio", "Service", IN_SERVICE, SDL_SCANCODE_F3, -1 },
};

// applied by the engine (they are bits of the cabinet's memory, not RAM values)
constexpr Cheat kCheats[] = {
	{ "Desbloquear a Ben Quadinaros", "Unlock Ben Quadinaros", 0, 0, 0, false, 1, 0 },
	{ "Desbloquear a Gasgano", "Unlock Gasgano", 0, 0, 0, false, 1, 0 },
};

constexpr Profile make()
{
	Profile p {};
	commonProfile(p);
	p.id = "swr";
	p.menuTitle[0] = "STAR WARS";
	p.menuTitle[1] = "RACER ARCADE";
	p.titleSubtitle = "Sega / LucasArts, 2000";
	p.boardName = "SEGA HIKARU";
	p.romZip = "podrace.zip";
	p.romZipAlt = "swracer.zip";
	p.biosZip = "hikaru.zip";
	p.cheats = kCheats;
	p.cheatCount = (int)std::size(kCheats);
	p.widescreen = true;
	p.options = kOptions;
	p.optionCount = (int)std::size(kOptions);
	p.controls = kControls;
	p.controlCount = (int)std::size(kControls);
	p.analogSticks = true;
	p.hidden = HideOnline | HideRegion | HideSmooth2d | HideDsp;
	p.machine = &kHikaruMachine;
	return p;
}
} // namespace

constexpr vnba::game::Profile kArcade = make();
