# Command-line runner of the arcade engine (tests, analysis): no window, pictures from the software renderer
# (FRAMEDUMP=<n> writes frames/f_<frame>.png). The program itself is built with the common base (docs/TECHNICAL.md).
CFLAGS=-O2 -g -I../third_party/miniz -ffp-contract=off -fno-strict-aliasing -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-misleading-indentation
CORE=sh4interp.o hikaru.o x76f100.o gpu.o mie.o z80.o crypt5881.o blockrt.o blk_module.o blk_stub.o hikaru_cp.o hikaru_gfx.o swrender.o romzip.o miniz.o arm7.o aica.o emu_core.o state.o main_cli.o

hikaru_run: $(CORE)
	$(CC) -rdynamic -o $@ $^ -lm -ldl
miniz.o: ../third_party/miniz/miniz.c
	$(CC) $(CFLAGS) -w -c $< -o $@
%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@
cpview: cpview.o hikaru_cp.o hikaru_gfx.o swrender.o miniz.o
	$(CC) -o $@ $^ -lm
clean:
	rm -f *.o hikaru_run cpview
.PHONY: clean
