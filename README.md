# STAR WARS RACER - RECOMP

Static recompilation of **Star Wars Racer Arcade** (Sega Hikaru, 2000) and **Star Wars Episode I Racer**
(Dreamcast, PAL) for Windows and Linux / Steam Deck.
Made by **Pocket_lucho** with Claude. [Leer en español](README.es.md)

The SH-4 machine code of each game is translated ahead of time to C (one function per basic block, checked
by hash at run time) and compiled to native code; whatever was not translated runs on a cycle-exact
interpreter, so the whole game always works.

Both games are in **one program** (left / right in the launcher changes the game), with the interface of my other
recompilations: the [common base](https://github.com/PocketLucho/DC-PC-Base-comun) (submodule `base/`) provides the
window, menus, controls, graphics options, save states and updater.

* **Arcade**: an original implementation of the Hikaru board written for this project (`emu/`): both SH-4s, the MIE
  I/O board (Z80 + JVS), two AICA sound boards (ARM7), the command processor, the GPU and the 2D layers.
* **Dreamcast**: the runtime of the common base, which besides NAOMI and Atomiswave is now a Dreamcast too (disc
  reader, BIOS calls, controller and memory card). It no longer uses Flycast and needs no console BIOS.

If you want to support me: https://buymeacoffee.com/pocket_lucho

## What you need

* Your own MAME romset of the arcade game: `podrace.zip` or `swracer.zip` (with the Hikaru BIOS
  `epr-23400a.ic94` inside, or in `hikaru.zip` next to it), and/or
* your own image of the Dreamcast game, PAL version T-23001D-50 (`.chd` or `.gdi`).
* Windows 10/11 64-bit, or Linux x86_64 (glibc 2.35+: SteamOS 3, Ubuntu 22.04 or later, Fedora, Arch...), with
  OpenGL 4.3, Vulkan 1.3 or, on Windows, DirectX 11.

**Neither this repository nor the released packages contain any code, graphics, sound or BIOS of the games.**
The recompiled code is generated on your PC from your own files.

## Getting started (Windows)

1. Unzip the package.
2. Copy `podrace.zip` (or `swracer.zip`) to `roms\` and/or the Dreamcast image to `dreamcast\`.
3. Run **`BUILD_GAME.bat`** once. It
   * downloads the free [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) compiler (180 MB, first time
     only, checked with SHA-256),
   * boots the game without window on the interpreter to read its program from memory and translates it to C
     (about 27,000 blocks for the arcade game, 38,000 for the Dreamcast one),
   * compiles it into `swr_game.dll` / `swrdc_game.dll` (a few minutes),
   * deletes the generated sources.
4. Run **`StarWarsRacer-Recomp.exe`**.

Coming from a version with Flycast, extract over it and repeat step 3: the memory card saves and the arcade's records
are kept.

## Getting started (Linux x86_64 / SteamOS)

Download `StarWarsRacer-Recomp-linux-x64.tar.gz`, extract it, copy the ROM and/or the disc image as above, run
`./build_game.sh` once and play with `./StarWarsRacer.sh`. Nothing has to be installed: SDL is built into the program,
and if there is no compiler (SteamOS) the builder downloads a portable one (Zig) into its own folder. On SteamOS do
this in Desktop Mode and then add `StarWarsRacer.sh` to Steam as a non-Steam game.

## Features

* Native speed (recompiled code, no JIT) with an exact interpreter fallback.
* One launcher for both games and the same pause menu: **save and load states**, reset, cheats, settings and quit, in
  Spanish and English.
* OpenGL, Vulkan or DirectX 11 in both games; internal resolution 1x-8x, FXAA, vertical sync, full screen, FPS counter
  and automatic quality on slow PCs.
* **16:9 widescreen** with a really wider view in both (on Dreamcast the on-screen markers are stretched).
* Keyboard and gamepad can be reassigned. Arcade: each stick is a lever, or triggers + stick.
* Arcade: MSAA, separate music and effects volume, cabinet country, service menu with persistent settings, and the
  hidden pilots Ben Quadinaros and Gasgano (the cabinet gives them after 50 Expert finishes / 700 plays).
* Dreamcast: game language and memory card (the same file as with Flycast).
* Updates from the menu.

## Building from source

    git clone --recursive https://github.com/PocketLucho/Star-Wars-Racer---Recompilation
    base/tools/package_linux.sh swr dist                               # Linux / SteamOS package
    LLVM_MINGW=/path/to/llvm-mingw base/tools/package_windows.sh swr dist   # Windows package (cross-compiled)

GitHub Actions builds the packages on every push; tags `v*` publish a release. They contain no game code: the builder
in them makes the game modules from the user's files. See [docs/TECHNICAL.md](docs/TECHNICAL.md); development history in
[docs/STATUS.es.md](docs/STATUS.es.md) (Spanish).

## Legal

* Licensed under the **GNU GPL v2** (see `LICENSE`). The common base started as a fork of Flycast (GPL v2).
  `third_party/miniz` (MIT) keeps its own licence.
* **No material copyrighted by Sega or Lucasfilm is included**: no ROM, BIOS, disc image, graphics, sound,
  music or translated game code. Graphics, sound and music are always read at run time from the user's ROM;
  the recompiled code (`swr_game.dll`, `swrdc_game.dll`, `libswr_game.so`, `libswrdc_game.so`) is generated on
  the user's PC and **must not be redistributed**.
* `swr/seeds_*.txt` only contain addresses of code entry points.
* The icons are original drawings; no official logos or characters are used.
* "Star Wars", "Star Wars Racer Arcade", "Episode I Racer", "SEGA", "Hikaru" and "Dreamcast" are trademarks
  of their owners and are only used to say what this software is compatible with. The project is not
  affiliated with or endorsed by them.
* This is not legal advice.
