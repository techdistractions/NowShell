# Testing NowShell

`make audit` checks the NE layout, executable size, relocations, controls, menu and icon resources, icon masks, selected implementation invariants and reproducibility. Assembly is restricted to i8086. It does not run Windows or establish runtime compatibility.

Run `make preflight` for the static check, then copy `BIN/NOWSHL.EXE` into your own test installation. Use a disposable copy or backup of each Windows fixture. Native Windows testing is explicit and does not run during normal build or audit. To invoke a local emulator or test harness through Make, set `NS_TEST_COMMAND` in the shell environment and run `make test`; the command's output and exit status are collected in `OUTPUT.ZIP`. No emulator, fixture or automated fixture runner is bundled.

Test on Windows 1.01, 2.03 and 3.0 real mode:

- Start as an application, then as the default shell.
- Browse drives and directories; launch programs and pass arguments.
- Copy, move, rename and delete scratch files; create and remove a directory.
- Edit and save text; browse larger text files.
- Check the icon, menus, Details checkmark, refresh, shortcuts and saved filters.
- Check time, memory display, window resizing and exit confirmation.

A successful test-command exit is not itself runtime qualification; inspect the resulting evidence and perform the checklist on the intended targets.

For font and import resolution qualification:

- Start on Windows 1.01, 2.03 and 3.0 real mode with no Font entry; check normal startup, both edit controls and all commands.
- Repeat with `[NowShell]` and `Font=Helv` in WIN.INI. Earlier Windows versions must retain their original font and behavior. On Windows 3, check the file list, path and status font, resizing, scrolling, Details and exit. The editor and command bar should retain the default font.
- Check an empty Font entry and an unavailable face (the GDI mapper may substitute a font).
- Repeat on OTVDM with `Font=MS Sans Serif`; confirm appearance and that the program closes normally.
- Runtime resolution of resident-library API ordinals is not proven by the static audit. Check startup on every target before replacing the default shell.
