NowShell
========

NowShell is a 4 KB file manager and replacement desktop shell for
Microsoft Windows 1.01, 2.03 and 3.0 real mode. It is designed for
8088-based PCs and floppy disk installations.

FEATURES
--------
  - Browse drives, directories and files.
  - Run programs with optional command-line arguments.
  - Copy, move, rename and delete files.
  - Create and remove directories.
  - Edit text files and view larger files page by page.
  - Display file sizes, directory totals and free disk space.
  - Display the time and free Windows memory in the title bar.
  - Customise program shortcuts and file filters in WIN.INI.
  - Choose a shared file-list, path and status font on Windows 3.

INSTALLATION
------------
Copy NOWSHL.EXE into your Windows directory. Run it from your existing
Windows shell to try it before making it your default shell.

The examples below assume Windows is installed in C:\WINDOWS. Use
your own Windows directory instead. Exit Windows before making changes
and choose unused backup filenames.

Windows 1.x and 2.x - replacing MS-DOS Executive (MSDOS.EXE)

  C:
  CD \WINDOWS
  COPY MSDOS.EXE MSDOS.BAK
  COPY NOWSHL.EXE MSDOS.EXE
  WIN

To restore MS-DOS Executive, exit Windows and copy MSDOS.BAK back to
MSDOS.EXE.

Windows 3.0 - replacing Program Manager (PROGMAN.EXE)

  C:
  CD \WINDOWS
  COPY SYSTEM.INI SYSTEM.BAK

Open SYSTEM.INI in a text editor and change the shell= line in the
existing [boot] section to:

  shell=NOWSHL.EXE

Save SYSTEM.INI and start Windows in real mode:

  WIN /R

To restore Program Manager, change the shell= line back to its original
value (normally shell=PROGMAN.EXE), or restore SYSTEM.INI from SYSTEM.BAK.
The original PROGMAN.EXE is left intact.

USING NOWSHELL
--------------
Double-click a drive or directory to browse it. Double-click a program
to run it, or select an item and choose File > Open.

Enter a program name or path in the command box, with any arguments,
then press Enter. Press Esc to clear the command box.

Select a file and use File > Copy, Move or Rename. Enter the new name
or destination in the command box and press Enter. For Copy and Move,
include the destination filename. File > Mkdir creates a directory.
File > Delete and Rmdir ask for confirmation.

View > Refresh reloads the file list. View > Details toggles file
sizes. View > Filter.. accepts a DOS wildcard such as *.TXT or *.*.

Open a TXT, LOG, CFG or INI file to edit it, or select a text file and
choose Editor > Edit. Editor > Save saves the file; Editor > Next
advances a read-only page; Editor > Close returns to the file list.

File > Exit exits Windows after confirmation.

CUSTOMISING WIN.INI
-------------------
Add the following sections to WIN.INI, or add entries to the existing
sections. Change the example program paths to match your installation.

[NowShell.Run]
Calculator=C:\WINDOWS\CALC.EXE
Notepad=C:\WINDOWS\NOTEPAD.EXE
Control Panel=C:\WINDOWS\CONTROL.EXE

[NowShell.Filters]
All files=*.*
Text files=*.TXT
Executables=*.EXE
Logs=*.LOG

The names on the left appear in the Programs and View menus. The values
on the right are commands or file patterns. Restart NowShell after
editing WIN.INI. On Windows 2 and 3, an ampersand before a letter marks
a menu shortcut, for example &Logs.

For Windows 3, add the following optional font setting:

[NowShell]
Font=Helv

Use the name of an installed font. MS Sans Serif is another example
for systems providing that face. Restart NowShell after changing it.
An empty or omitted Font entry retains the default font.

LIMITS
------
  - Font selection applies to the file list, path header and status on
    Windows 3 and later only; earlier versions retain their default.
    Font height is fixed at 10 pixels. Use a fixed-width face for
    aligned Details columns. Windows may substitute an unavailable face.
  - DOS 8.3 filenames and paths; use unquoted names.
  - Program commands: up to 126 characters. File filters: one DOS
    wildcard up to 12 characters.
  - Each shortcut/filter section uses a 1,024-byte key-name cache,
    including separators.
  - Text files up to 8,190 bytes can be edited, subject to the native
    Windows text control. Larger files are viewed read-only in pages.
  - Text saves use NS.TMP and NS.BAK in the working directory. Existing
    files with those names may prevent saving. Keep important backups.
  - Rmdir operates on empty directories. Directory totals assume less
    than 4 GiB of matching files.
  - The memory display reports the largest contiguous free Windows
    memory block, rather than total free memory.
  - This build has passed static and reproducibility checks. Test it
    on your Windows installation before replacing the default shell.
