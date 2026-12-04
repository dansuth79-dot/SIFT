@echo off
setlocal
cd /d "%~dp0"
rem Builds SIFT in Release and turns it into Installer\Output\SIFT-x.x.x-Windows-Setup.exe

call build.bat /nocopy || (pause & exit /b 1)

if not exist "build\SIFT_artefacts\Release\VST3\SIFT.vst3" (echo The VST3 build is missing - send the errors above to Claude. & pause & exit /b 1)
if not exist "build\SIFT_artefacts\Release\Standalone\SIFT.exe" (echo The standalone build is missing - send the errors above to Claude. & pause & exit /b 1)

set "ISCC="
for %%P in ("%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" "%ProgramFiles%\Inno Setup 6\ISCC.exe" "%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe") do if exist %%P set "ISCC=%%~P"
if not defined ISCC (
  echo.
  echo Inno Setup 6 isn't installed. Install it with:
  echo     winget install JRSoftware.InnoSetup
  echo then run make_installer.bat again.
  pause & exit /b 1
)

echo.
echo Making the installer...
"%ISCC%" /Q "Installer\SIFT Setup.iss" || (echo. & echo Installer failed - copy the errors above and send them to Claude. & pause & exit /b 1)

echo.
echo Done:
dir /b "Installer\Output\*.exe"
explorer "Installer\Output"
pause
