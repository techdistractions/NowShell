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
ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS ?= -O2 -Wall -Wextra -std=c99
# A native .exe suffix also works on Unix hosts.
HOST = BUILD/ne.exe
PACK_LIMIT = 4096
PACK_OUT = BIN/NOWSHL.EXE
S = SRC/SHELL
.PHONY: all audit clean
all:
	@mkdir -p BUILD BIN
	@rm -f $(PACK_OUT)
	"$(CC)" $(CFLAGS) -DLIMIT=8192u -o $(HOST) TOOLS/ne.c
	"$(AS)" --32 --divide -I $(S) -o BUILD/shell.o $(S)/nowshl.s
	"$(LD)" -m elf_i386 --no-check-sections -T $(S)/shell.ld -o BUILD/shell.elf BUILD/shell.o
	"$(OBJCOPY)" -O binary -j .text BUILD/shell.elf BUILD/code.bin
	"$(OBJCOPY)" -O binary -j .data BUILD/shell.elf BUILD/data.bin
	"$(NM)" -n BUILD/shell.elf > BUILD/symbols.txt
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
	./BUILD/packemit.exe BUILD/RAW.EXE BUILD/stub.bin BUILD/stub.sym BUILD/NOWSHL.EXE
	./BUILD/cpucheck.exe BUILD/RAW.EXE BUILD/NOWSHL.EXE
	mv BUILD/NOWSHL.EXE $(PACK_OUT)
	sha256sum $(PACK_OUT)

audit: all
	cp $(PACK_OUT) BUILD/first.exe
	+$(MAKE) --no-print-directory all
	cmp BUILD/first.exe $(PACK_OUT)
	rm -f BUILD/first.exe
	@echo 'PASS: reproducible build.'

clean:
	rm -rf BUILD BIN
