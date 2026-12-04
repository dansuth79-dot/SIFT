@echo off
setlocal
cd /d "%~dp0"
rem  build.bat           - build, then copy the VST3 into Common Files\VST3\Switchkicker (run as admin)
rem  build.bat /nocopy   - build only (used by make_installer.bat)

where cmake >nul 2>nul || (echo CMake not found. Run this from the "Developer Command Prompt for VS" or install CMake. & pause & exit /b 1)

echo Configuring...
cmake -B build -A x64 || goto :fail
echo Building (first build downloads JUCE, give it a few minutes)...
cmake --build build --config Release --parallel || goto :fail

set "VST3=build\SIFT_artefacts\Release\VST3\SIFT.vst3"
set "APP=build\SIFT_artefacts\Release\Standalone\SIFT.exe"

echo.
echo Built:
echo   %APP%
echo   %VST3%
if /i "%~1"=="/nocopy" exit /b 0

echo.
set "DEST=%CommonProgramFiles%\VST3\Switchkicker\SIFT.vst3"
echo Copying VST3 to %DEST% ...
rem remove the old copy from the top of the VST3 folder so the DAW doesn't see two
if exist "%CommonProgramFiles%\VST3\SIFT.vst3" rmdir /s /q "%CommonProgramFiles%\VST3\SIFT.vst3" 2>nul
xcopy /E /I /Y /Q "%VST3%" "%DEST%" >nul 2>nul && (echo Done - rescan plugins in Ableton.) || (echo Couldn't copy - right-click build.bat and Run as administrator, or copy the .vst3 folder yourself.)
echo.
pause
exit /b 0

:fail
echo.
echo Build failed - copy the errors above and send them to Claude.
if /i not "%~1"=="/nocopy" pause
exit /b 1
