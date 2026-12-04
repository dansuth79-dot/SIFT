# SIFT by Switchkicker (Powered by Freesound)

Search Freesound, audition with the arrow keys, GET the full-quality original, drag it onto a track.
No Python needed - everything runs inside the plugin.

## Build (for testing on your own PC)
Double-click `build.bat` (Run as administrator so it can copy the VST3 into Common Files\VST3\Switchkicker).
Close Ableton first. The standalone app is in `build\SIFT_artefacts\Release\Standalone`.

## Make the installer (for giving SIFT away)
1. Once only: install Inno Setup 6 - in a terminal run `winget install JRSoftware.InnoSetup`
2. Double-click `make_installer.bat`. It builds SIFT in Release and makes
   `Installer\Output\SIFT-<version>-Windows-Setup.exe`, then opens that folder.
3. Test it: run the setup .exe, open Ableton, rescan, load SIFT on a MIDI track.

The installer puts the VST3 in `Common Files\VST3\Switchkicker\SIFT.vst3`, the app in
`Program Files\Switchkicker\SIFT` with a Start menu shortcut (desktop shortcut optional),
adds an uninstaller to Windows' Apps list, and removes the old `VST3\SIFT.vst3` copy.
Uninstalling leaves the user's Freesound login and downloaded sounds alone.

New version: change the version in `CMakeLists.txt` (project line) and `#define AppVersion`
in `Installer\SIFT Setup.iss`, then run make_installer.bat. It installs over the old one.

## Download folder (v1.0.1)
Settings (gear) > SAVE DOWNLOADED SOUNDS TO: CHANGE... picks any drive/folder, OPEN shows it in Explorer,
USE DEFAULT goes back to Documents\Switchkicker\SIFT. "New folder for each search" saves into a subfolder
named after the search. If the chosen drive is unplugged, sounds go to the default folder and SIFT says so.

## First run
SIFT opens with a "LOG IN WITH FREESOUND" screen. Click it, log in on Freesound's website and click Authorize.
SIFT picks the login up automatically - no API keys needed. Each user logs in with their own free Freesound account.
Account / log out: the settings button (top right) or click the FREESOUND status pill.

## Use
- Type and press ENTER. Filters on the left: type, length, BPM, key, note, lossless, commercial-safe.
- Up / Down: audition (AUTO on). SPACE: play/stop. ENTER or GET or double-click: download the original.
- Drag a READY sound (row or DRAG TO TRACK) onto an audio track.
- MIDI notes play the selected sound (C3 = original pitch). OUTPUT knob = level.
- Knobs: drag up/down, Shift = fine, double-click = reset, mouse wheel / arrow keys = nudge.

Originals: Documents\Switchkicker\SIFT. Previews cache: %APPDATA%\Switchkicker\SIFT\previews (safe to delete).
Freesound allows 500 original downloads a day; auditioning previews doesn't count.
