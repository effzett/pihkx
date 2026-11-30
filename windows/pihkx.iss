; Inno-Setup-Skript fuer PIHKX (Windows x64)
; Wird im GitHub-Workflow gebaut:
;   ISCC.exe /DMyAppVersion=x.y.z /DDistDir=<Ordner mit PIHKX.exe + DLLs> windows\pihkx.iss
; Standard: Installation nur fuer den aktuellen Benutzer (keine Admin-Rechte),
; nach %LOCALAPPDATA%\Programs\PIHKX. Im Dialog kann man alternativ
; "fuer alle Benutzer" waehlen (dann mit Admin-Rechten nach Program Files).
; PIHKX ist ein eigenes Programm und kann neben PIHK installiert sein.

#ifndef MyAppVersion
  #define MyAppVersion "0.0.0"
#endif
#ifndef DistDir
  #error DistDir muss per /DDistDir=... angegeben werden
#endif

#define MyAppName "PIHKX"
#define MyAppExe  "PIHKX.exe"

[Setup]
; AppId nie aendern, sonst erkennt Windows Updates nicht als dieselbe Anwendung
; (bewusst verschieden von PIHK)
AppId={{553E03A2-695D-43D8-9A4F-2479E414BCAE}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher=zenmeister
AppPublisherURL=https://github.com/effzett/pihkx
AppSupportURL=https://github.com/effzett/pihkx/issues
AppUpdatesURL=https://github.com/effzett/pihkx/releases
VersionInfoVersion={#MyAppVersion}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=..\resources\pihkx.ico
WizardImageFile=wizard-gross-100.bmp,wizard-gross-200.bmp
WizardSmallImageFile=wizard-klein-100.bmp,wizard-klein-200.bmp
UninstallDisplayIcon={app}\{#MyAppExe}
UninstallDisplayName={#MyAppName} {#MyAppVersion}
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
OutputBaseFilename=PIHKX-{#MyAppVersion}-win64-setup

[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExe}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
