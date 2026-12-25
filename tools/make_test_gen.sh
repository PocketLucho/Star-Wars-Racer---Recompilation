#!/bin/bash
# Writes a tiny synthetic builder/gen (no game code) in the arcade generator's format, so CI can test the module
# toolchain of a package:   tools/make_test_gen.sh <package dir>
set -e
G="$1/builder/gen"; mkdir -p "$G"
cat > "$G/aot_gen_00.cpp" <<'X'
#include "sh4sem.h"
#include "blockrt.h"
void B_0c020500_00000000(Cpu *c) { c->pc = c->pr; c->cycles += 2; }
X
cat > "$G/aot_gen_table.cpp" <<'X'
#include "sh4sem.h"
#include "blockrt.h"
void B_0c020500_00000000(Cpu *c);
const BlkEntry blk_table[] = { {0x0c020500u, 0x00000000u, 4u, B_0c020500_00000000} };
const int blk_count = 1;
X
