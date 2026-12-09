; Inno Setup script for Alpha Synthox (Windows x64)
; Build: ISCC /DAppVersion=1.0.0 /DSourceDir=<artefacts dir> /DOutputDir=<dir> installer.iss

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\build\AlphaSynthox_artefacts\Release"
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif

[Setup]
AppId={{7B1C4F0E-5A2D-4E8B-9C61-A1F5D3B2E7C4}
AppName=Alpha Synthox
AppVersion={#AppVersion}
AppPublisher=Alpha Synthox
AppPublisherURL=https://github.com/djfabiobachata/Alpha-Synthox
DefaultDirName={autopf}\Alpha Synthox
DefaultGroupName=Alpha Synthox
DisableProgramGroupPage=yes
OutputDir={#OutputDir}
OutputBaseFilename=Alpha-Synthox-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Alpha Synthox {#AppVersion}

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in (FL Studio, Ableton Live, Cubase, Studio One, Reaper...)"; Types: full custom
Name: "standalone"; Description: "Standalone application"; Types: full custom

[Files]
Source: "{#SourceDir}\VST3\Alpha Synthox.vst3\*"; DestDir: "{commoncf64}\VST3\Alpha Synthox.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourceDir}\Standalone\Alpha Synthox.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Alpha Synthox"; Filename: "{app}\Alpha Synthox.exe"; Components: standalone
Name: "{autodesktop}\Alpha Synthox"; Filename: "{app}\Alpha Synthox.exe"; Components: standalone; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: standalone; Flags: unchecked

[Run]
Filename: "{app}\Alpha Synthox.exe"; Description: "Launch Alpha Synthox"; Components: standalone; Flags: nowait postinstall skipifsilent
