# The arcade game's board (Sega Hikaru): the engine in emu/, linked into the base's program.
get_filename_component(_emu "${NAOMI_GAME_DIR}/../emu" ABSOLUTE)
get_filename_component(_miniz "${NAOMI_GAME_DIR}/../third_party/miniz" ABSOLUTE)
set(_src machine.cpp emu_core.c hikaru.c gpu.c hikaru_cp.c hikaru_gfx.c sh4interp.c blockrt.c blk_module.c blk_stub.c
	blockgen.c mie.c z80.c x76f100.c crypt5881.c aica.c arm7.c romzip.c state.c swrender.c render_gl.c render_vk.c)
if(WIN32)
	list(APPEND _src render_d3d11.c)
endif()
list(TRANSFORM _src PREPEND "${_emu}/")
add_library(swr_hikaru STATIC ${_src} "${_miniz}/miniz.c")
set_target_properties(swr_hikaru PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_include_directories(swr_hikaru PUBLIC "${_emu}")
target_include_directories(swr_hikaru PRIVATE "${_miniz}" "${NAOMI_BASE}/core" "${NAOMI_BASE}/core/deps/libretro-common/include"
	"${NAOMI_BASE}/core/deps/Vulkan-Headers/include")
# strict floating point: the blocks and the interpreter must give the same results on every compiler
target_compile_options(swr_hikaru PRIVATE $<$<CONFIG:Release>:-O2> -fno-strict-aliasing -ffp-contract=off -w)
target_link_libraries(${NAOMI_PROGRAM} PRIVATE swr_hikaru)
# the profiles (compiled in the runtime) name the arcade's options and SDL's key codes
target_include_directories(vnba_runtime_objs PRIVATE "${_emu}" "${NAOMI_BASE}/core/deps/SDL/include")
if(NOT TARGET SDL2::SDL2-static)
	target_link_libraries(vnba_runtime_objs PRIVATE SDL2::SDL2)
endif()
