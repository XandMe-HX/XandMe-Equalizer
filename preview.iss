[Setup]
AppId=XandMeEqualizer
AppName=XandMe Equalizer
AppVersion=0.10.0-preview
DefaultDirName={localappdata}\Programs\XandMeEqualizer
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=installer
OutputBaseFilename=XandMeEqualizer-Preview
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
[Files]
Source: "dist\XandMe Equalizer.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "dist\LICENSE-Lucide.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "dist\XandMe-OBS.lua"; DestDir: "{app}"; Flags: ignoreversion
Source: "tools\rvc\*.cmd"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\*.py"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\RESOURCE-AND-DIRECTMIC.md"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\RVC.md"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
[Icons]
Name: "{userprograms}\XandMe Equalizer"; Filename: "{app}\XandMe Equalizer.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\XandMe Equalizer"; Filename: "{app}\XandMe Equalizer.exe"; WorkingDir: "{app}"
