[Setup]
AppName=Reggaeton Melody Pro
AppVersion=0.1.0
AppPublisher=VM Music
DefaultDirName={autopf}\VM Music\Reggaeton Melody Pro
DefaultGroupName=VM Music
OutputBaseFilename=ReggaetonMelodyPro-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0

[Files]
Source: "..\build\RMP_artefacts\Release\Standalone\Reggaeton Melody Pro.exe"; DestDir: "{app}"
Source: "..\build\RMP_artefacts\Release\VST3\Reggaeton Melody Pro.vst3\*"; DestDir: "{commoncf64}\VST3\Reggaeton Melody Pro.vst3"; Flags: recursesubdirs
Source: "..\build\RMPFX_artefacts\Release\VST3\Reggaeton Melody Pro FX.vst3\*"; DestDir: "{commoncf64}\VST3\Reggaeton Melody Pro FX.vst3"; Flags: recursesubdirs

[Icons]
Name: "{group}\Reggaeton Melody Pro"; Filename: "{app}\Reggaeton Melody Pro.exe"
Name: "{autodesktop}\Reggaeton Melody Pro"; Filename: "{app}\Reggaeton Melody Pro.exe"
