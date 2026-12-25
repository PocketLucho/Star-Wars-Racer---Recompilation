// What the arcade's profile (swr/game/arcade.cpp) and its engine (machine.cpp) share: the order of its
// options (Settings > Options) and the numbers of its controls.
#pragma once
enum { OPT_MSAA, OPT_GAMEPAD, OPT_LEVER_SPEED, OPT_MUSIC, OPT_EFFECTS, OPT_REGION };
enum {	// 0-15 as a libretro joypad (the scripted tests press them by number)
	IN_BOOST = 0, IN_COIN = 2, IN_START = 3, IN_BOTH_UP = 4, IN_BOTH_DOWN = 5, IN_STEER_LEFT = 6, IN_STEER_RIGHT = 7,
	IN_SELECT_PREV = 10, IN_SELECT_NEXT = 11, IN_TEST = 14, IN_SERVICE = 15,
	IN_LEFT_UP = 20, IN_LEFT_DOWN, IN_RIGHT_UP, IN_RIGHT_DOWN,
};
