NOWSHELL 0.0.127 (b127 P1)
=======================
A 4 KiB file manager and replacement desktop shell for Microsoft Windows
1.01, 2.03 and 3.0 real mode. Designed for 8086/8088 PCs and floppy disks.
NOWSHL.EXE is 4,096 bytes. No external packer, decompressor or additional
runtime DLL is required. Clipboard operations are keyboard-only in the
editor. Read-only previews allow Copy only.

INSTALLATION
------------
Copy NOWSHL.EXE into your Windows directory and run it from your current
shell before replacing that shell.
Exit Windows before changing files.
The examples assume C:\WINDOWS; substitute your actual directory.
Use unused backup names and keep the original shell.

Windows 1.x / 2.x:
  C:
  CD \WINDOWS
  COPY MSDOS.EXE MSDOS.BAK
  COPY NOWSHL.EXE MSDOS.EXE
  WIN
Restore by exiting Windows and copying MSDOS.BAK back to MSDOS.EXE.

Windows 3.0:
  C:
  CD \WINDOWS
  COPY SYSTEM.INI SYSTEM.BAK
Edit the existing [boot] section of SYSTEM.INI:
  shell=NOWSHL.EXE
Start with WIN /R. Restore the original shell= entry (normally
PROGMAN.EXE) or restore SYSTEM.BAK. PROGMAN.EXE itself is not replaced.

USING NOWSHELL
--------------
Double-click a drive or directory to browse, or a program to launch it.
Enter a program path and optional arguments in the command box; Enter
submits and Esc clears the box. File > Open opens the selected item.

Use File > Copy, Move or Rename, then enter the requested destination
or new name. Include a filename for a single-file Copy or Move.
File > Mkdir creates a directory; Rmdir removes an empty directory.
Delete and Rmdir request confirmation. File > Exit asks for confirmation.

Ctrl+click a file or press Space on a selected file to toggle its tag.
A '+' before the name identifies tagged files; the footer shows the
count. Select another row without clearing tags. With tags present,
Copy and Delete act on the tagged files rather than the highlighted row.
For tagged Copy, supply a destination directory. Esc in the file list
clears tags. Always check the tag count before confirming deletion.

Keyboard: Enter opens, Backspace goes up, Home/End go to the first/last
row, Delete deletes, F5 copies, and letters cycle matching entries.
View > Refresh reloads the list; Details toggles file sizes; Filter..
accepts a DOS wildcard such as *.TXT or *.*. Select a configured filter
from the View menu to apply it directly.

Open TXT, LOG, CFG or INI files or choose Editor > Edit. Editor > Save
saves the file, Next advances a read-only page, and Close returns to
browsing. Cut: Ctrl+X or Shift+Delete; Copy: Ctrl+C or Ctrl+Insert;
Paste: Ctrl+V or Shift+Insert. The title bar shows the build number,
24-hour clock and free memory;
the footer shows matching file sizes, tag count and free disk space.

CUSTOMISING WIN.INI
-------------------
Add or extend these sections, using your actual program paths:

[NowShell.Run]
Calculator=C:\WINDOWS\CALC.EXE
Notepad=C:\WINDOWS\NOTEPAD.EXE
Control Panel=C:\WINDOWS\CONTROL.EXE

[NowShell.Filters]
All files=*.*
Text files=*.TXT
Executables=*.EXE
Logs=*.LOG

Names on the left appear in Programs and View; values are commands or
wildcards. Restart NowShell after editing WIN.INI. Windows 2 and 3
support menu mnemonics using '&' before a letter, e.g. &Logs.

Windows 3 optional shared list/path/status font:
[NowShell]
Font=Helv
Use an installed font; a fixed-width face keeps Details aligned.
Restart NowShell; omit Font or leave it blank for the default.

LIMITS AND COMPATIBILITY
------------------------
- DOS 8.3 filenames and unquoted paths; commands up to 126 characters;
  filters are single DOS wildcards up to 12 characters.
- Shortcut/filter sections each use a 1,024-byte key-name cache.
- Edit text files up to 8,190 bytes, subject to the native edit control;
  larger files are read-only in pages. Saves use NS.TMP and NS.BAK;
  existing files with these names may prevent saving. A successful save
  removes its own temporary backup. Keep any pre-existing recovery files.
- Directory totals assume less than 4 GiB of matching files. Free memory
  is the largest contiguous free Windows block, not total free memory.
- Font selection is Windows 3 only, with a fixed 10-pixel font height.
- Tagging may briefly redraw part of the native file list on slow PCs.
- The clock updates on browser refresh and tag changes, not continuously.
- Real mode only. Protected-mode startup is not supported.

Source build: see DOCS/BUILD.md in the source distribution.
