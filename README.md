# NowShell

A 4 KB file manager and replacement desktop shell for Microsoft Windows 1.01,
2.03 and 3.0 real mode, designed for 8088 PCs and floppy disk installations.

Browse and manage files, launch programs, edit text, view disk and memory
information, and customise program shortcuts, file filters and the Windows 3 file-list font
through WIN.INI.
NowShell can replace MS-DOS Executive or Program Manager.

[User guide and installation instructions](README.TXT)

## Building

GNU Make, a native C compiler and GNU ELF binutils with i386 support are
required. See the build instructions for toolchain configuration.

```sh
make
make audit
```

The executable is written to `BIN/NOWSHL.EXE`. Build and audit evidence is
collected in `OUTPUT.ZIP`.

[Build instructions](DOCS/BUILD.md) · [Testing](DOCS/TESTING.md)
