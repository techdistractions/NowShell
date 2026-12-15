# Runtime checks

`make audit` verifies the binary structure and reproducible builds. It does
not execute the Windows interface. Test on Windows 1.01, 2.03 and 3.0
real mode (`WIN /R` on Windows 3.0), using disposable files. If using DOSBox-X,
750 fixed cycles is a useful slow-machine test. Record which executable and
Windows version were used.

- Start NOWSHL.EXE; browse drives and directories, use filters, launch a program.
- Tag two files, untag one, change selection, and copy/delete tagged files.
  Check the visible markers, count and actual destination/source files.
- In a new scratch directory create A.TXT and B.TXT. Edit A.TXT, append
  FIRST, save, reopen and confirm FIRST. Append SECOND, save, reopen and
  confirm both markers. Edit B.TXT, append THIRD and save. Verify both files
  on disk and that NS.TMP and NS.BAK are absent after normal saves.
- Create an unrelated NS.BAK in the scratch directory. Attempt another save;
  confirm the existing backup and original file are unchanged. Remove the
  scratch backup only after checking it. Repeat with an existing NS.TMP.
- Verify that an over-limit file is read-only and that a failed save does not
  overwrite the original. Test keyboard clipboard operations with selected text: Ctrl+C/X/V,
  Ctrl+Insert, Shift+Insert and Shift+Delete. Verify with Notepad or the
  Clipboard viewer that text is exchanged through the Windows clipboard.
  Check that ordinary typing, selection and Delete still work, and that
  read-only previews permit Copy but not Cut/Paste. Record results for
  each Windows version.
- For WinSlim integration, test a copy of the Windows installation. Preserve
  the original module header, resource flags and resource offsets when
  integrating the shell; boot and verify the menu and file browser.

For a custom native test command, set NS_TEST_COMMAND before `make test`.
The command runs after the static checks. No emulator or Windows installation
is bundled with the source distribution.

## Clock and loader checks

Start NowShell from the working Windows 1.01, 2.03 and 3.0
real-mode shells before using it as a replacement shell. Confirm the title
reads NowShell b104 [HH:MM|memory] with the largest free-memory block. Check
midnight, single-digit hours/minutes and 23:59 where practical. Refresh
the browser or toggle a tag to update the clock. Confirm footer totals,
font override and all six keyboard shortcuts remain functional.

NowShell refuses DPMI protected-mode startup by design.
