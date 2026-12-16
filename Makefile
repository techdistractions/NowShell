# Current standalone NowShell 0.0.127 (b127 P1).
.DEFAULT_GOAL := all
.NOTPARALLEL:
-include LOCAL.mk
CROSS ?=
PYTHON ?= python3
AS = $(CROSS)as
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
OBJDUMP = $(CROSS)objdump
NM = $(CROSS)nm
export AS LD OBJCOPY OBJDUMP NM

.PHONY: all audit clean
all:
	$(PYTHON) SRC/B127/build.py

audit: all
	cp BIN/NOWSHL.EXE BUILD/first.exe
	+$(MAKE) --no-print-directory all
	cmp BUILD/first.exe BIN/NOWSHL.EXE
	rm -f BUILD/first.exe
	$(PYTHON) SRC/B127/test_bootstrap.py
	@echo 'PASS: reproducible build and bootstrap instruction-model audit.'

clean:
	rm -rf BUILD BIN
