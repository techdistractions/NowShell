# GNU Make, a native C compiler, GNU ELF binutils and standard shell tools.
.DEFAULT_GOAL := all
.NOTPARALLEL:
SHELL := sh
-include LOCAL.mk
CROSS ?=
AS = $(CROSS)as
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
NM = $(CROSS)nm
OBJDUMP = $(CROSS)objdump
ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS ?= -O2 -Wall -Wextra -std=c99
# A native .exe suffix also works on Unix hosts.
HOST = BUILD/ne.exe
PACK_LIMIT = 4096
PACK_OUT = BIN/NOWSHL.EXE
NATIVE_OUT = BIN/NOWSHLB.EXE
S = SRC/SHELL
.PHONY: all audit check setup output clean test preflight _build _audit _setup
all audit check setup output test preflight clean:
	+@sh TOOLS/build.sh "$@" "$(MAKE)"
_setup:
	@mkdir -p BUILD BIN
	"$(CC)" $(CFLAGS) -DLIMIT=8192u -o $(HOST) TOOLS/ne.c
	"$(AS)" --version
	"$(LD)" -V
	"$(OBJCOPY)" --version
	"$(NM)" --version
	"$(OBJDUMP)" --version
	@printf '.code16\n.arch i8086\nnop\n' > BUILD/probe.s
	"$(AS)" --32 --divide -o BUILD/probe.o BUILD/probe.s
	"$(LD)" -m elf_i386 -T $(S)/shell.ld --no-check-sections -o BUILD/probe.elf BUILD/probe.o
_build: _setup
	"$(AS)" --32 --divide -I $(S) -o BUILD/shell.o $(S)/nowshl.s
	"$(LD)" -m elf_i386 --no-check-sections -T $(S)/shell.ld -o BUILD/shell.elf BUILD/shell.o
	"$(OBJCOPY)" -O binary -j .text BUILD/shell.elf BUILD/code.bin
	"$(OBJCOPY)" -O binary -j .data BUILD/shell.elf BUILD/data.bin
	"$(NM)" -n BUILD/shell.elf > BUILD/symbols.txt
	"$(OBJDUMP)" -D -b binary -m i8086 -M intel BUILD/code.bin > BUILD/disassembly.txt
	"$(AS)" --32 -o BUILD/menu.o $(S)/menu.s
	"$(OBJCOPY)" -O binary -j .data BUILD/menu.o BUILD/menu.bin
	./$(HOST) emit BUILD/code.bin BUILD/data.bin BUILD/symbols.txt BUILD/menu.bin $(S)/NOWSHELL16.ICN $(S)/NOWSHELL16.TXT BUILD/RAW.EXE
	./$(HOST) audit BUILD/RAW.EXE $(S)/NOWSHELL16.ICN BUILD/menu.bin $(S)/NOWSHELL16.TXT
	"$(CC)" $(CFLAGS) -o BUILD/codec.exe PACK/codec.c -lm
	"$(CC)" $(CFLAGS) -DPACK_LIMIT=$(PACK_LIMIT) -o BUILD/packemit.exe PACK/emit.c
	"$(CC)" $(CFLAGS) -DPACK_LIMIT=$(PACK_LIMIT) -o BUILD/cpucheck.exe PACK/cpucheck.c
	cd BUILD && ./codec.exe RAW.EXE
	cd BUILD && "$(AS)" --32 -o stub.o ../PACK/stub.s
	"$(LD)" -m elf_i386 -Ttext=0 -e start -o BUILD/stub.elf BUILD/stub.o
	"$(OBJCOPY)" -O binary -j .text BUILD/stub.elf BUILD/stub.bin
	"$(NM)" -n BUILD/stub.elf > BUILD/stub.sym
	./BUILD/packemit.exe BUILD/RAW.EXE BUILD/stub.bin BUILD/stub.sym $(PACK_OUT)
	./BUILD/cpucheck.exe BUILD/RAW.EXE $(PACK_OUT)
	cp BUILD/RAW.EXE $(NATIVE_OUT)
	sha256sum $(PACK_OUT) $(NATIVE_OUT)
_audit:
	cmp BUILD/RAW.EXE $(NATIVE_OUT)
	./$(HOST) audit BUILD/RAW.EXE $(S)/NOWSHELL16.ICN BUILD/menu.bin $(S)/NOWSHELL16.TXT
	./BUILD/cpucheck.exe BUILD/RAW.EXE $(PACK_OUT)

