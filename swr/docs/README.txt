STAR WARS RACER - RECOMP (Windows x64)
======================================
Made by Pocket_lucho with Claude.  https://buymeacoffee.com/pocket_lucho
Source code and license (GPL v2): https://github.com/PocketLucho/Star-Wars-Racer---Recompilation

Both games in one program: Star Wars Racer Arcade (Sega Hikaru) and Star Wars Episode I Racer
(Dreamcast). In the launcher, left / right changes the game.

This package contains NO game code, graphics, sound or BIOS.

First steps
-----------
1. Copy your own files (both games or just one):
   - Arcade: your MAME romset podrace.zip (or swracer.zip) to the "roms" folder. The Hikaru BIOS
     (epr-23400a.ic94) can be inside that zip or in hikaru.zip next to it.
   - Dreamcast: your PAL image T-23001D-50 (.chd, or .gdi with its tracks) to the "dreamcast"
     folder. The console's BIOS is not needed.
2. Run BUILD_GAME.bat once. It downloads the llvm-mingw compiler (180 MB, the first time only),
   translates each game's program to C++ and compiles it into swr_game.dll and swrdc_game.dll
   (a few minutes).
3. Run StarWarsRacer-Recomp.exe.
Those .dll files come from YOUR copy of the game: personal use only, do not distribute them.

Updating from an earlier version
--------------------------------
Extract over it and run BUILD_GAME.bat once: the Dreamcast module of the Flycast versions
does not work here. Your saves are kept: the Dreamcast memory card (data) and the arcade's
settings and records (swracer.nv, which moves to the data folder).
No longer used, you can delete them: SWRacer-Launcher.exe, SWRacer-DC-Recomp.exe, launcher.ini,
swracer.ini and emu.cfg.

Menus
-----
Esc or Tab (Back + Start or the guide button on a gamepad) opens the pause menu: save and load
states, settings, cheats, reset and quit. F11 full screen.
Settings > Video: internal resolution, 16:9 widescreen, FXAA, OpenGL / Vulkan / DirectX 11, FPS.
Settings > Options: what is particular to each game (MSAA, levers, music and effects volume and
country for the arcade; language for Dreamcast).
Settings > Controls: every key and button can be changed.

Arcade: default controls
------------------------
  5 coin (Back)    Enter start and accept (Start)    Space BOOST (A)
  Up / Down: both levers, forward is throttle    A/Z left lever    K/M right lever
  Left / Right: turn; in the menus, choose (LB / RB)
  F2 test, F3 service
  Gamepad: each stick is a lever, or triggers + left stick (Settings > Options).
Cheats: Ben Quadinaros and Gasgano appear in SELECT PODRACER with "previous" from Anakin.

Dreamcast: default controls
---------------------------
  Z X C V = A B X Y    A / S = L and R triggers    Enter start    arrows = d-pad
  Gamepad: the same buttons; the left stick and the triggers are analog.
