; Windows-installer voor Vocal Rack (Inno Setup 6.3 of nieuwer, gratis: https://jrsoftware.org)
;
; 1) Bouw eerst op Windows:
;      cmake -B build -G "Visual Studio 17 2022"
;      cmake --build build --config Release
; 2) Open dit bestand in Inno Setup en klik op Compile.
;    De installer verschijnt in de map dist\

#define AppName "Vocal Rack"
#define AppVersion "0.1.0"
#define AppPublisher "VocalRack Audio"
#define Artefacts "..\..\build\VocalRack_artefacts\Release"

[Setup]
AppId={{08E06FF4-FEB5-4521-98F0-007F32F6CABA}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\..\dist
OutputBaseFilename=VocalRack-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#AppName}

[Types]
Name: "full";   Description: "Alles installeren"
Name: "custom"; Description: "Zelf kiezen"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (FL Studio, Ableton, Cubase, Reaper)"; Types: full custom
Name: "app";  Description: "Standalone app"; Types: full

[Files]
; VST3 gaat altijd naar de standaard VST3-map, zodat elke DAW hem vindt
Source: "{#Artefacts}\VST3\Vocal Rack.vst3\*"; DestDir: "{commoncf64}\VST3\Vocal Rack.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\Standalone\Vocal Rack.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\Vocal Rack.exe"; Components: app
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\Vocal Rack.exe"; Components: app; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Snelkoppeling op het bureaublad"; Components: app; Flags: unchecked

[Run]
Filename: "{app}\Vocal Rack.exe"; Description: "Vocal Rack nu starten"; Components: app; Flags: nowait postinstall skipifsilent
