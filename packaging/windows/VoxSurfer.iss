#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef ArtefactsDir
  #error Pass /DArtefactsDir=<absolute Release artefacts directory>
#endif
#ifndef InstallerOutputDir
  #define InstallerOutputDir "..\..\dist"
#endif

[Setup]
AppId={{CD61A641-C2B7-414A-BCFA-3BDB1491CADC}
AppName=VoxSurfer
AppVersion={#AppVersion}
AppPublisher=VoxSurfer
DefaultDirName={autopf}\VoxSurfer
DefaultGroupName=VoxSurfer
DisableProgramGroupPage=yes
OutputDir={#InstallerOutputDir}
OutputBaseFilename=VoxSurfer-{#AppVersion}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
PrivilegesRequired=admin
CloseApplications=yes
UninstallDisplayName=VoxSurfer
UninstallDisplayIcon={app}\VoxSurfer.exe
InfoBeforeFile=welcome.txt

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
Source: "..\..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}\Licenses"; Flags: ignoreversion
Source: "..\..\Assets\Inter-LICENSE.txt"; DestDir: "{app}\Licenses"; Flags: ignoreversion
Source: "{#ArtefactsDir}\Standalone\VoxSurfer.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ArtefactsDir}\VST3\VoxSurfer.vst3\*"; DestDir: "{commoncf64}\VST3\VoxSurfer.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\VoxSurfer"; Filename: "{app}\VoxSurfer.exe"
Name: "{autodesktop}\VoxSurfer"; Filename: "{app}\VoxSurfer.exe"; Tasks: desktopicon
