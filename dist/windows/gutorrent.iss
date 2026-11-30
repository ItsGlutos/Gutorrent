; Gutorrent - Inno Setup installer script
; Build the payload first (CMake) and populate ..\..\stage with the deployed
; application, then compile this script with:
;   "C:\Program Files\Inno Setup 7\ISCC.exe" dist\windows\gutorrent.iss
;
; The icon is the official Gutorrent icon shipped in the source tree
; (src\icons\gutorrent.ico), also embedded in the built executable.

#define AppName "Gutorrent"
#ifndef AppVersion
  #define AppVersion "5.4.0-alpha1"
#endif
#ifndef AppVersion4
  #define AppVersion4 "5.4.0.0"
#endif
#define AppExeName "qbittorrent.exe"
#define AppPublisher "Gutorrent"
#define AppURL "https://github.com/ItsGlutos/Gutorrent"

; Directory holding the deployed application (exe + Qt runtime + DLLs).
; Override from the command line with: ISCC.exe /DStageDir=C:\path\to\stage ...
#ifndef StageDir
  #define StageDir "..\..\stage"
#endif

[Setup]
AppId={{7C4E2B1A-9D6F-4A83-B5C2-3E8F1D0A6B47}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}
DefaultDirName={autopf}\Gutorrent
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
; Upgrades keep the previous folder and the user's task choices.
UsePreviousAppDir=yes
UsePreviousTasks=yes
; Per-user install: no UAC prompt, no administrator rights required.
; {autopf} resolves to %LOCALAPPDATA%\Programs for this mode.
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist\installer
OutputBaseFilename=Gutorrent-{#AppVersion}-x64-setup
SetupIconFile=..\..\src\icons\gutorrent.ico
UninstallDisplayIcon={app}\{#AppExeName}
UninstallDisplayName={#AppName} {#AppVersion}
LicenseFile=license.txt
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no
VersionInfoVersion={#AppVersion4}
VersionInfoProductVersion={#AppVersion4}
VersionInfoProductTextVersion={#AppVersion}
VersionInfoDescription={#AppName} Setup
VersionInfoCompany={#AppPublisher}
VersionInfoCopyright=Copyright (C) 2026 The Gutorrent authors

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "startupicon"; Description: "Iniciar o {#AppName} com o Windows"; GroupDescription: "OpÃ§Ãµes:"; Flags: unchecked
Name: "assoc"; Description: "Associar arquivos .torrent e links magnet ao {#AppName}"; GroupDescription: "OpÃ§Ãµes:"

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Registry]
; --- File / URL associations (current user) ---
Root: HKA; Subkey: "Software\Classes\.torrent"; ValueType: string; ValueName: ""; ValueData: "Gutorrent.File.Torrent"; Flags: uninsdeletevalue; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.File.Torrent"; ValueType: string; ValueName: ""; ValueData: "Torrent File"; Flags: uninsdeletekey; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.File.Torrent\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExeName},0"; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.File.Torrent\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExeName}"" ""%1"""; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.File.Torrent\shell\open"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "{#AppName}"; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\magnet"; ValueType: string; ValueName: ""; ValueData: "URL:Magnet URI"; Flags: uninsdeletekey; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\magnet"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\magnet\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExeName},0"; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\magnet\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExeName}"" ""%1"""; Tasks: assoc
; --- Default Apps registration ---
Root: HKA; Subkey: "Software\{#AppName}\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#AppName}"; Flags: uninsdeletekey; Tasks: assoc
Root: HKA; Subkey: "Software\{#AppName}\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Cliente BitTorrent em Qt"; Tasks: assoc
Root: HKA; Subkey: "Software\{#AppName}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".torrent"; ValueData: "Gutorrent.File.Torrent"; Tasks: assoc
Root: HKA; Subkey: "Software\{#AppName}\Capabilities\URLAssociations"; ValueType: string; ValueName: "magnet"; ValueData: "Gutorrent.Url.Magnet"; Tasks: assoc
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#AppName}"; ValueData: "Software\{#AppName}\Capabilities"; Flags: uninsdeletevalue; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.Url.Magnet"; ValueType: string; ValueName: ""; ValueData: "Magnet URI"; Flags: uninsdeletekey; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.Url.Magnet\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExeName},0"; Tasks: assoc
Root: HKA; Subkey: "Software\Classes\Gutorrent.Url.Magnet\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExeName}"" ""%1"""; Tasks: assoc
; --- Install location ---
Root: HKA; Subkey: "Software\{#AppName}"; ValueType: string; ValueName: "InstallLocation"; ValueData: "{app}"; Flags: uninsdeletekey
; --- Run at Windows startup ---
Root: HKA; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#AppName}"; ValueData: """{app}\{#AppExeName}"""; Flags: uninsdeletevalue; Tasks: startupicon

[Run]
Filename: "{app}\{#AppExeName}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall
