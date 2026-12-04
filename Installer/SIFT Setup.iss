; SIFT by Switchkicker - Windows installer (Inno Setup 6.5 or newer)
; Built automatically by make_installer.bat, or open this file in Inno Setup and press Compile.
; Expects a Release build in ..\build (run build.bat or make_installer.bat first).

#define AppName      "SIFT"
#define AppVersion   "1.0.1"
#define AppPublisher "Switchkicker Audio"
#define AppURL       "https://switchkick.gumroad.com/l/sift"
#define BuildDir     "..\build\SIFT_artefacts\Release"

[Setup]
; Never change AppId - it's how Windows knows a new version is an update of this one.
AppId={{1957823B-DDC7-444B-8796-98856C8850F5}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
VersionInfoVersion={#AppVersion}
VersionInfoCompany={#AppPublisher}
VersionInfoDescription={#AppName} installer
DefaultDirName={autopf}\Switchkicker\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
DefaultGroupName=Switchkicker
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
MinVersion=10.0
WizardStyle=modern
WizardImageFile=Art\wizard_202.png,Art\wizard_336.png,Art\wizard_430.png
WizardSmallImageFile=Art\small_58.png,Art\small_87.png,Art\small_116.png
SetupIconFile=Art\SIFT.ico
UninstallDisplayIcon={app}\SIFT.ico
UninstallDisplayName={#AppName} by Switchkicker
OutputDir=Output
OutputBaseFilename=SIFT-{#AppVersion}-Windows-Setup
Compression=lzma2/ultra64
SolidCompression=yes
CloseApplications=yes

[Types]
Name: "full";   Description: "Plugin and standalone app"
Name: "plugin"; Description: "Plugin only"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3"; Description: "SIFT VST3 plugin";        Types: full plugin custom; Flags: fixed
Name: "app";  Description: "SIFT standalone app";     Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: app; Flags: unchecked

[InstallDelete]
; Remove the copy that build.bat used to put straight in the VST3 folder, so the DAW doesn't see two SIFTs.
Type: filesandordirs; Name: "{commoncf64}\VST3\SIFT.vst3"

[Files]
Source: "{#BuildDir}\VST3\SIFT.vst3\*"; DestDir: "{commoncf64}\VST3\Switchkicker\SIFT.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\SIFT.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "Art\SIFT.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\SIFT"; Filename: "{app}\SIFT.exe"; Components: app
Name: "{autodesktop}\SIFT";  Filename: "{app}\SIFT.exe"; Components: app; Tasks: desktopicon

[Run]
Filename: "{app}\SIFT.exe"; Description: "Open the SIFT app now"; Components: app; Flags: nowait postinstall skipifsilent unchecked

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Switchkicker\SIFT.vst3"
; The Switchkicker VST3 folder is only removed if nothing else is in it.
Type: dirifempty; Name: "{commoncf64}\VST3\Switchkicker"
Type: dirifempty; Name: "{app}"
; Your Freesound login and downloaded sounds (Documents\Switchkicker\SIFT) are left alone.

[Messages]
WelcomeLabel2=This will install [name/ver] on your computer.%n%nSIFT puts Freesound's library of sounds inside your DAW. It's free - all you need is a free Freesound account.%n%nPlease close your DAW before continuing.
FinishedLabel=SIFT is installed.%n%nOpen your DAW, rescan plugins, and load SIFT on a MIDI or instrument track. The first time it opens, click LOG IN WITH FREESOUND.

