# Build NowShell

Use GNU Make, a POSIX shell and standard utilities (including `sha256sum`),
a native C99 compiler such as GCC with its standard math library, and GNU
ELF binutils (`as`, `ld`, `objcopy`, `nm`, `objdump`) supporting i386 ELF32
and strict i8086 assembly. On Windows, use MSYS2 or an equivalent environment
with ELF-capable binutils; PE/COFF-only binutils are not sufficient.

    make
    make audit

The final executable is `BIN/NOWSHL.EXE`. `make audit` checks the NE
structure, bootstrap CPU simulations and independent byte-identical builds.
`OUTPUT.ZIP` contains local build evidence. `make clean` removes generated
files. `make setup` probes the toolchain; `make output` recollects evidence.
The normal native collector requires no ZIP tool; a failed bootstrap can
fall back to Info-ZIP or Windows PowerShell if available.

Compression uses the included C encoder and NE packager in `PACK/`, compiled
by the same C compiler. The included 8086 bootstrap is assembled by the
same binutils. There is no external packer, decompressor, Python, Windows SDK,
proprietary linker, or emulator requirement for the normal build/static audit.
The released executable is self-extracting, not dependent on a host tool.

If necessary, copy `LOCAL.example.mk` to ignored `LOCAL.mk` and set `CROSS`
to the ELF toolchain prefix and `CC` to the native C compiler. Alternatively,
pass Make variables on the command line. `MAKE.BAT` is an optional Windows
launcher for GNU Make; set `NS_MAKE` or `NS_MSYS2` if auto-detection fails.

Release b84: packed executable 4,092 bytes; unpacked NE 4,536 bytes.
The on-disk limit is 4,096 bytes. Native runtime qualification is separate
from static checks. The optional local runtime/video audit is not part of
the public distribution and is not needed to build NowShell.

Source layout: `SRC/SHELL/` (assembly and resources), `TOOLS/` (native NE
emitter and build driver), `PACK/` (self-contained compression and checks).
