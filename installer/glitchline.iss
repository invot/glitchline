#define AppVersion "1.0.0"
[Setup]
AppId={{8A6E24B5-B235-4E98-BEB7-56F4E0D451CA}
AppName=glitchline
AppVersion={#AppVersion}
AppPublisher=Cdbx
DefaultDirName={autopf}\glitchline
DefaultGroupName=glitchline
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=glitchline-{#AppVersion}-windows-x64-setup
SetupIconFile=..\Source\platform\app.ico
UninstallDisplayIcon={app}\glitchline.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
[Components]
Name: "vst3"; Description: "VST3 audio effect"; Types: full compact custom; Flags: fixed
Name: "standalone"; Description: "Standalone app"; Types: full custom
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked; Components: standalone
[Files]
Source: "..\dist\glitchline.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
Source: "..\dist\glitchline.vst3\*"; DestDir: "{commoncf64}\VST3\glitchline.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "..\docs\QUICKSTART.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD_PARTY.txt"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{group}\glitchline"; Filename: "{app}\glitchline.exe"; Components: standalone
Name: "{autodesktop}\glitchline"; Filename: "{app}\glitchline.exe"; Tasks: desktopicon; Components: standalone
[Run]
Filename: "{app}\glitchline.exe"; Description: "Launch glitchline"; Flags: nowait postinstall skipifsilent; Components: standalone
