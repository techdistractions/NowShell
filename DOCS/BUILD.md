# Building NowShell

## Requirements

- GNU Make and a POSIX shell with standard utilities (`mkdir`, `rm`, `cp`, `cmp`, `mv`, `cat`, `sha256sum`). On Windows, an MSYS2 or equivalent environment is suitable.
- A native C99 compiler, such as GCC, to build the host NE utility.
- GNU ELF binutils (`as`, `ld`, `objcopy`, `nm`, `objdump`) supporting ELF32 i386 and strict i8086 assembly. Native Linux x86 binutils or an x86 ELF cross-toolchain are suitable. Windows PE/COFF-only binutils are not.

No Python, Windows SDK, proprietary linker, emulator, executable packer or Windows system files are required for building or auditing. The host C program emits NE headers and relocations, checks resources and writes an ordinary ZIP archive; it is not part of the target executable.

From the repository root:

```sh
make
make audit
```

The resulting executable is `BIN/NOWSHL.EXE`. Build and audit evidence is collected in `OUTPUT.ZIP`, including error logs when a build fails. If the native collector cannot be built on a fresh checkout, the script falls back to Info-ZIP `zip` or Windows PowerShell when available. Neither is required on a successful build.

## Toolchain configuration

If the native tools are on PATH, no configuration is needed. For a prefixed ELF cross-toolchain, copy `LOCAL.example.mk` to `LOCAL.mk` and set the prefix, including any directory and trailing hyphen, for example:

```make
CROSS = C:/tools/elf/bin/x86_64-elf-
CC = gcc
```

Use forward slashes. The configuration file is ignored by Git. You can also set Make variables at invocation, e.g. `make audit CROSS=x86_64-elf-`. Individual `AS`, `LD`, `OBJCOPY`, `NM`, `OBJDUMP`, `CC` and `CFLAGS` can be overridden using Make variables. On Windows, use a configured MSYS2 shell or the optional `MAKE.BAT` launcher in Command Prompt. The launcher checks `NS_MAKE`, `NS_MSYS2`, PATH and common devkitPro/MSYS2 installation directories. Set `NS_MAKE` to the full path to `make.exe` or `NS_MSYS2` to the MSYS2 root to override detection. It adds the selected tool directories to the child PATH only. If GCC is not available on PATH it also checks the selected MSYS2 installation for UCRT64 or MinGW GCC. The build does not install packages or change global settings.

## Targets

| Target | Result |
|---|---|
| `make` | Fresh source build and ZIP collection. |
| `make audit` | Build, static inspection, independent rebuild, binary comparison and ZIP collection. |
| `make output` | Recollect current evidence. |
| `make setup` | Compile the host utility and probe GNU ELF tools. |
| `make preflight` | Static audit before manual native testing. |
| `make test` | Run the explicitly configured local test command after static audit. |
| `make clean` | Remove generated files and evidence. |

The complete, uncompressed executable must not exceed 4,096 bytes. The target is strict 8086/8088 with a native Windows 1/2/3-compatible NE header, icon, menus and ordinal relocations. Maintain the zero-Python requirement throughout the build, audit and evidence collection. Runtime qualification must be recorded separately from static checks.

## Layout

- `SRC/SHELL/` — assembly source, public build profile, menu resource, icon and ELF linker script.
- `TOOLS/ne.c` — native host NE emitter, static inspector and ZIP collector.
- `TOOLS/build.sh` — local Make target orchestration and evidence collection.
- `DOCS/` — build and testing instructions.

Generated files, executables, test fixtures and local configuration are not source-controlled. Distribute generated release executables separately.
