# The game's part of the packages (sourced by base/tools/package_common.sh, start_package): the arcade's
# module is compiled with the headers of its own engine, and the Dreamcast disc has its own folder.
mkdir -p "$PKG/builder/sdk_swr" "$PKG/dreamcast"
for f in sh4.h sh4exec.h sh4sem.h optable.h blockrt.h swrmod.h blk_module_game.cpp; do cp "$GAME_DIR/../emu/$f" "$PKG/builder/sdk_swr/"; done
echo "Copy your .chd (or .gdi + tracks) here / Copia aqui tu .chd (o .gdi con sus pistas)" > "$PKG/dreamcast/PUT_YOUR_DISC_HERE.txt"
