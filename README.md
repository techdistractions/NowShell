# NowShell

A **4 KiB** native file manager and replacement shell for Windows 1.01,
2.03 and 3.0 (real mode), designed for the IBM PC/XT and 8086/8088 CPUs.

**Current build: b84 — 4,092 bytes on disk.**

- Browse drives, directories and files; launch applications.
- Copy, move, rename, delete, mkdir and rmdir; tag multiple files for copy/delete.
- Built-in text editor, file filters, details view and WIN.INI program shortcuts.
- Clock, free memory and disk statistics, in a native Windows interface.

See [README.TXT](README.TXT) for installation, keyboard controls, WIN.INI
examples and known limitations. See [DOCS/BUILD.md](DOCS/BUILD.md) for
source builds. No external executable packer or Python is required.

Windows 1/2/3 were exercised at 750 cycles in DOSBox-X. The Windows 2/3
filesystem checks passed; Windows 1 audit completion and Windows 3
visual qualification remain incomplete. Brief tagging redraw is expected.

[Downloads and releases](https://github.com/techdistractions/NowShell/releases)
