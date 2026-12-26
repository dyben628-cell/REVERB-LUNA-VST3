[Setup]
AppName=Reverb Luna
AppVersion=1.0.0
AppPublisher=Joseph Tineo
DefaultDirName={autopf}\Joseph Tineo\Reverb Luna
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=Output
OutputBaseFilename=ReverbLuna_Setup_1.0.0_x64

[Files]
Source: "..\build\ReverbLuna_artefacts\Release\VST3\Reverb Luna.vst3\*"; DestDir: "{commoncf64}\VST3\Reverb Luna.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\docs\MANUAL.md"; DestDir: "{app}"; Flags: ignoreversion
