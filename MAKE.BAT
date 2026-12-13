@echo off
setlocal
pushd "%~dp0"
if not defined NS_MAKE if defined NS_MSYS2 if exist "%NS_MSYS2%\usr\bin\make.exe" set "NS_MAKE=%NS_MSYS2%\usr\bin\make.exe"
if not defined NS_MAKE for /f "delims=" %%I in ('where make.exe 2^>nul') do if not defined NS_MAKE set "NS_MAKE=%%I"
if not defined NS_MAKE for %%R in ("%SystemDrive%\devkitPro\msys2" "%SystemDrive%\msys64" "%SystemDrive%\msys32") do if not defined NS_MAKE if exist "%%~R\usr\bin\make.exe" set "NS_MAKE=%%~R\usr\bin\make.exe"
if not defined NS_MAKE goto missing
if not exist "%NS_MAKE%" goto missing
for %%I in ("%NS_MAKE%") do set "PATH=%%~dpI;%PATH%"
for %%I in ("%NS_MAKE%") do for %%R in ("%%~dpI..\..") do set "MSYSROOT=%%~fR"
where gcc.exe >nul 2>&1
if errorlevel 1 for %%D in (ucrt64 mingw64 mingw32) do if exist "%MSYSROOT%\%%D\bin\gcc.exe" set "HOSTGCC=%MSYSROOT%\%%D\bin"
if defined HOSTGCC set "PATH=%HOSTGCC%;%PATH%"
echo GNU Make: %NS_MAKE%
"%NS_MAKE%" -f Makefile %*
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
:missing
echo GNU Make not found. Set NS_MSYS2 to your MSYS2 root or NS_MAKE to make.exe.
if not exist BUILD mkdir BUILD
>BUILD\LAUNCH_ERROR.TXT echo GNU Make not found. Build NOT RUN.
powershell -NoProfile -Command "Compress-Archive -LiteralPath 'BUILD\LAUNCH_ERROR.TXT' -DestinationPath 'OUTPUT.ZIP' -Force"
popd
exit /b 1
