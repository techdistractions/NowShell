# Build NowShell

Use GNU Make, a POSIX shell and standard utilities (including `sha256sum`),
a native C99 compiler such as GCC with its standard math library, and GNU
ELF binutils (`as`, `ld`, `objcopy`, `nm`, `objdump`) supporting i386 ELF32
and strict i8086 assembly. On Windows, use MSYS2 or an equivalent environment
with ELF-capable binutils; PE/COFF-only binutils are not sufficient.

    make
    make audit

Both executables are produced by the default build:

- `BIN/NOWSHL.EXE`: compressed standalone NE (4,096-byte ceiling).
- `BIN/NOWSHLB.EXE`: native uncompressed NE for WIN100.BIN / WIN200.BIN.

`make audit` checks the NE structure, bootstrap CPU simulations and
independent byte-identical builds of both variants.
`OUTPUT.ZIP` contains local build evidence. `make clean` removes generated
files. `make setup` probes the toolchain; `make output` recollects evidence.
The normal native collector requires no ZIP tool; a failed bootstrap can
fall back to Info-ZIP or Windows PowerShell if available.

Compression uses the included C encoder and NE packager in `PACK/`, compiled
by the same C compiler. The included 8086 bootstrap is assembled by the
same binutils. There is no external packer, decompressor, Python, Windows SDK,
proprietary linker, or emulator requirement for the normal build/static audit.
The standalone executable is self-extracting; NOWSHLB.EXE uses no runtime
unpacking. Neither depends on a host tool.

If necessary, copy `LOCAL.example.mk` to ignored `LOCAL.mk` and set `CROSS`
to the ELF toolchain prefix and `CC` to the native C compiler. Alternatively,
pass Make variables on the command line. `MAKE.BAT` is an optional Windows
launcher for GNU Make; set `NS_MAKE` or `NS_MSYS2` if auto-detection fails.

Version 0.0.84: NOWSHL.EXE is 4,092 bytes; NOWSHLB.EXE is 4,536 bytes.
Only NOWSHL.EXE is subject to the 4,096-byte ceiling.

Source layout: `SRC/SHELL/` (assembly and resources), `TOOLS/` (native NE
emitter and build driver), `PACK/` (self-contained compression and checks).
