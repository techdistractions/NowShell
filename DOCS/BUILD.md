# Build NowShell 0.0.127 (b127 P1)

The current release is the standalone 4,096-byte NOWSHL.EXE. The
build requires Python 3, GNU Make, POSIX shell utilities and GNU ELF
binutils supporting i386 ELF32 and 8086 assembly (as, ld, objcopy,
objdump and nm). No Windows binaries, SDK, proprietary linker, external
decompressor or emulator are needed to build.

On Windows, use an ELF-capable toolchain under WSL or MSYS2.
Run these commands from the repository/source ZIP root:

    make
    make audit
    make clean

The first command produces BIN/NOWSHL.EXE. It checks the exact release
size and SHA-256. Audit rebuilds twice, compares their bytes, and runs
the instruction-level 8086 bootstrap model with four relocation seeds
and one protected-mode rejection case. This is not a native Windows test.

For a cross-toolchain, set CROSS to the binutils prefix (e.g.
make CROSS=i686-elf-). Override PYTHON if Python 3 is named differently.
MAKE.BAT is an optional launcher for a compatible GNU Make setup.

## Source layout

SRC/B127/shell.s is the byte-faithful recovered assembly of the
user-tested b127 payload; many instruction encodings are intentionally
literal bytes. It is not the earlier hand-factored b104 source.
The six .hex files represent the shell's initial data, its MZ/NE
metadata, import locations, fixups and original resources.
stub.s is the 8086 decompressor. build.py assembles both parts, applies
the call filter and regenerates the compressed stream by replaying
final.tokens, then emits the complete standalone executable. The search
program anneal.c and search.log record the earlier compression search;
they are not required for normal builds. The token parse is tied to this
payload; code edits may require a fresh token parse and NE layout update.

Older SRC/SHELL, PACK and TOOLS directories in Git are retained for
historical reference, not used by this release build. Neither WIN200.BIN
nor any Windows installation files are included in the release packages.

## Release validation

Expected size: 4,096 bytes.
Expected SHA-256:
4e74ccf459b8a47b71beb80ec8e408f648bffbb6bddad32114dd19cb2bcf1741

The underlying b127 shell was user-confirmed working, including menu
filters. P1 retains its decoded code/data, native menu and icon.
The recovered build report distinguishes instruction-model checks from
native Windows testing. A fresh native three-version compatibility
sweep was not performed for P1.
