; Lintel Windows installer.
;
; Per-user installation: no elevation, the browser lives under %LOCALAPPDATA%\Lintel.
; Build with:
;   Installer\Windows\stage.ps1 -BuildDir Build -Version 0.1.0
;   iscc /DAppVersion=0.1.0 /DStageDir=Build\windows-stage Installer\Windows\Lintel.iss
;
; The installer only registers Lintel in Windows Settings. Windows does not let an installer pick the default
; browser on the user's behalf: the user chooses it in ms-settings:defaultapps.

#ifndef AppVersion
    #define AppVersion "0.1.0"
#endif

; Windows file version resources cannot carry a prerelease suffix.
#ifndef VersionInfoVersion
    #define VersionInfoVersion "0.1.0"
#endif

#ifndef AppExeName
    #define AppExeName "ladybird.exe"
#endif

#ifndef StageDir
    #define StageDir "..\..\Build\windows-stage"
#endif

#ifndef OutputDir
    #define OutputDir "..\..\Build\packages"
#endif

#ifndef IconFile
    #define IconFile "lintel.ico"
#endif

#define AppName "Lintel"
#define AppPublisher "Lintel"
#define AppId "{{6B9C2F4A-1D3E-4A7B-9C5D-2E8F0A1B3C4D}"
#define AppUserModelID "Lintel.Browser"

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppCopyright=Copyright (c) 2026 Lintel contributors
DefaultDirName={localappdata}\Lintel
DefaultGroupName=Lintel
DisableProgramGroupPage=yes
AllowNoIcons=yes
LicenseFile=..\..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Lintel-{#AppVersion}-x64-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
CloseApplications=yes
RestartApplications=no
ChangesAssociations=yes
UsePreviousAppDir=yes
SetupIconFile={#IconFile}
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\lintel.ico
VersionInfoCompany={#AppPublisher}
VersionInfoDescription={#AppName} Browser Installer
VersionInfoProductName={#AppName}
VersionInfoProductVersion={#VersionInfoVersion}
VersionInfoVersion={#VersionInfoVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.OpenDefaultApps=Open Windows Settings to choose Lintel as your default browser
russian.OpenDefaultApps=Открыть параметры Windows, чтобы выбрать Lintel браузером по умолчанию

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#IconFile}"; DestDir: "{app}"; DestName: "lintel.ico"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Lintel"; Filename: "{app}\bin\{#AppExeName}"; IconFilename: "{app}\lintel.ico"; AppUserModelID: "{#AppUserModelID}"
Name: "{userdesktop}\Lintel"; Filename: "{app}\bin\{#AppExeName}"; IconFilename: "{app}\lintel.ico"; Tasks: desktopicon; AppUserModelID: "{#AppUserModelID}"

[Run]
Filename: "{app}\bin\{#AppExeName}"; Description: "{cm:LaunchProgram,Lintel}"; Flags: nowait postinstall skipifsilent
Filename: "ms-settings:defaultapps"; Description: "{cm:OpenDefaultApps}"; Flags: shellexec nowait postinstall skipifsilent unchecked

[Registry]
; The same per-user registration that DefaultBrowserWindows::ensure_registered() writes at runtime. Keeping both in
; sync means the browser appears in Default apps before the user opens the welcome page.
Root: HKCU; Subkey: "Software\Lintel\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#AppName}"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Lintel\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Lintel Browser"
Root: HKCU; Subkey: "Software\Lintel\Capabilities"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: "{app}\bin\{#AppExeName},0"
Root: HKCU; Subkey: "Software\Lintel\Capabilities\URLAssociations"; ValueType: string; ValueName: "http"; ValueData: "Lintel.Browser.URL"
Root: HKCU; Subkey: "Software\Lintel\Capabilities\URLAssociations"; ValueType: string; ValueName: "https"; ValueData: "Lintel.Browser.URL"
Root: HKCU; Subkey: "Software\Lintel\Capabilities\FileAssociations"; ValueType: string; ValueName: ".html"; ValueData: "Lintel.Browser.HTML"
Root: HKCU; Subkey: "Software\Lintel\Capabilities\FileAssociations"; ValueType: string; ValueName: ".htm"; ValueData: "Lintel.Browser.HTML"
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "Lintel"; ValueData: "Software\Lintel\Capabilities"; Flags: uninsdeletevalue

Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.URL"; ValueType: string; ValueName: ""; ValueData: "Lintel URL"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.URL"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.URL"; ValueType: string; ValueName: "FriendlyTypeName"; ValueData: "Lintel URL"
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.URL\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\bin\{#AppExeName},0"
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.URL\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\bin\{#AppExeName}"" ""%1"""

Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.HTML"; ValueType: string; ValueName: ""; ValueData: "Lintel HTML Document"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.HTML"; ValueType: string; ValueName: "FriendlyTypeName"; ValueData: "Lintel HTML Document"
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.HTML\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\bin\{#AppExeName},0"
Root: HKCU; Subkey: "Software\Classes\Lintel.Browser.HTML\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\bin\{#AppExeName}"" ""%1"""

[Code]
// The shortcut uses the same AppUserModelID as the running process, so every window and its notifications stay under
// one taskbar identity. Nothing here changes the user's default browser; Windows owns that choice.
