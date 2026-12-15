# Build NowShell

## Requirements

GNU Make, a POSIX shell with standard utilities (including `sha256sum`),
a C99 compiler with the standard math library (such as GCC), and GNU ELF
binutils (`as`, `ld`, `objcopy`, `nm`) supporting i386 ELF32 and 8086 assembly.
On Windows, use MSYS2 with ELF-capable binutils; PE/COFF-only binutils are
not sufficient.

## Build

    make

The executable is `BIN/NOWSHL.EXE` (4,094 bytes). The build enforces the
4,096-byte limit and checks the executable structure and decompressor.

    make audit
    make clean

`make audit` rebuilds twice and compares the results. `make clean` removes
all generated files. Static checks do not replace testing in Windows.

On Windows, `MAKE.BAT` is an optional GNU Make launcher. If needed, set
`NS_MAKE` to the path of make.exe or `NS_MSYS2` to your MSYS2 installation.
For a cross-toolchain, copy `LOCAL.example.mk` to `LOCAL.mk` and set `CROSS`
to the ELF binutils prefix and `CC` to your host C compiler.

The included compressor builds with the same tools. No external packer,
Windows SDK, proprietary linker or emulator is required to compile.
NowShell targets Windows 1.01, 2.03 and 3.0 real mode.
