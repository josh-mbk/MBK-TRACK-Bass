#define AppName "MBK TRACK Bass"
#define AppVersion "1.0.0"
#define AppPublisher "MBK"

[Setup]
AppId={{B7A1C5E2-4D3F-4C8A-9E21-6F0A5D7C1B34}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
; Dossier VST3 standard (modifiable dans le wizard si ton DAW utilise un autre dossier)
DefaultDirName={commoncf64}\VST3
AppendDefaultDirName=no
DirExistsWarning=no
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=icon.ico
WizardImageFile=wizard_large.bmp
WizardSmallImageFile=wizard_small.bmp
UninstallDisplayName={#AppName}
OutputDir=..\dist
OutputBaseFilename=MBK_TRACK_Bass_Setup_{#AppVersion}

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\MBKTrackBass_artefacts\Release\VST3\MBK TRACK Bass.vst3\*"; \
    DestDir: "{app}\MBK TRACK Bass.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
