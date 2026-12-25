# Technical notes

## Layout

| Folder | What |
|---|---|
| `base/` | Submodule: the common base (program, menus, controls, save states, updater, graphics presentation, builder and packaging templates, and the runtime that is the Dreamcast). See its README. |
| `swr/` | What this game tells the base: `game.env` (names), `game/` (the two profiles: `arcade.cpp`, `dreamcast.cpp`), `game.cmake` (links the arcade engine), `package.sh`, seeds (entry addresses only), icon and package docs. |
| `emu/` | The arcade's engine (C): the Hikaru machine and its SH-4 core. `machine.cpp` is its side of the base's `vnba::game::Machine`; `render_gl.c`, `render_vk.c`, `render_d3d11.c` draw on the program's window; `blockgen.c` is the block generator; `main_cli.c` a runner for tests (`make -C emu hikaru_run`). |
| `tools/` | Generators of the opcode tables and of the OpenGL shaders, analysis scripts. |

## Block recompilation (arcade)

The Dreamcast game uses the base's generator; this is the arcade's own.

* `blockgen` decodes basic blocks from a RAM image starting at the seed addresses and follows static
  branches. Each block becomes `B_<pc>_<fnv1a>(Cpu*)`, built from the same `SEM_OP_*` macros the interpreter
  uses (`sh4sem.h`), so both always agree.
* At run time `blockrt.c` looks the PC up in the table and compares the FNV-1a hash of the code in RAM with
  the one the block was generated from. A mismatch (self-modified or reloaded code) or a missing block falls
  back to the interpreter for that block. Timing is counted in cycles identically on both paths.
* Idle loops (vblank waits, the slave mailbox) are skipped only at the loop head while the condition holds.

## Game module

The program loads `swr_game.dll` / `libswr_game.so` (`blk_module.c`): it exports `swr_module_init(const SwrHost*)` and
returns `SwrModule{abi, cpu_size, machine, table, count}`. The blocks reach memory through the function pointers in
`SwrHost` (`swrmod.h`). ABI number, `sizeof(Cpu)` and machine name are checked.

The builder runs the program with `VNBA_TITLE=swr VNBA_GENERATE=<dir>`: `machine.cpp` runs 3000 frames on the
interpreter and `blockgen.c` writes `aot_gen_*.cpp` from the RAM of both CPUs and the seeds. They are compiled with the
headers in `builder/sdk_swr` and `blk_module_game.cpp`, then deleted. `swrdc_game.*` is the base's kind of module.

To extend coverage: `hikaru_run -misses <file>` and add the addresses (not the bytes) to `swr/seeds_swr.txt`.

## Hikaru

* Two SH-4 (master/slave) with their on-chip peripherals; the comm (link) board is absent.
* MIE: Z80 running the board's own program from the ROM set, JVS, two 93C46 EEPROMs. `swracer.nv` holds the
  SRAM and both EEPROMs. Region is byte 5 of the MIE EEPROM.
* Sound: two AICA, each with an ARM7 running Sega's driver. AICA 1 effects, AICA 2 music.
* Command processor (`hikaru_cp.c`): viewports, model matrices, materials, texheads, lightsets, meshes.
  `hikaru_gfx.c` turns its output into clip-space vertices with per-vertex lighting and fog.
* Renderers (`render.h`), all on the window and device of the base's program: the TEXRAM is bound as it is (R16_UINT)
  and decoded, wrapped, mip-mapped and filtered in the fragment shader; reversed 32-bit depth; MSAA; the 2D layers of
  the Eurasia chip are composed over or under the 3D by coverage. OpenGL 4.3 uses the Vulkan shaders converted by
  `tools/gl_shaders.py` (clip space y down, depth 0..1 through glClipControl when there is one). The HLSL is checked
  on Linux with glslang's HLSL front end. OpenGL and Vulkan give the same picture (compared frame by frame).
* Levers: analog channels 0 and 1, 0x4000 = all the way forward (full throttle), 0xC000 = all the way back.
* BOOST button: JVS output 0x08 feeds a solenoid that holds the button down once pressed. The game checks it: without
  it, it counts a failure in every race with a boost and ends up showing SOLENOID ERR at the finish (`mie.c`).
* Save states (`state.c`): the whole machine, deflated. The cabinet's memory (`data/swracer.nv`) is left out of what a
  state brings back.
* Framebuffer blender (command 181: bit 24 enable, bits 16-23 rate): the 3D picture of the frame before is
  mixed over the new one before the 2D layers, `new = kept*k + drawn*(1-k)`. The game uses it while boosting.

## Dreamcast

The base's `Board::Dreamcast` (see its README): disc image, BIOS calls, Maple bus with controller and memory card, and
its renderer, sound and SH-4. `swr/game/dreamcast.cpp` has the profile and the widescreen hook: the function that builds
the camera (8C0872B4, PAL) works out the vertical angle from the field of view and the aspect, then the frustum; the
hook widens the aspect by 4/3 between the two. The picture is 16:9 only while that camera is in use, so the videos stay
4:3. Its 2D (flat strips at 1/w = 2) is squeezed back into the middle 4:3. The game runs with FPSCR RM=0
(`fpscrDefault`): with another value the generated blocks are never used. Seeds: `swr/seeds_swrdc.txt`.
