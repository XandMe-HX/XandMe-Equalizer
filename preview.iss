[Setup]
AppId=XandMeEqualizer
AppName=SONELIS
AppPublisher=XandMe
UninstallDisplayName=SONELIS
UninstallDisplayIcon={app}\XandMe Equalizer.exe
SetupIconFile=assets\XandMe.ico
AppVersion=0.11.0-preview
VersionInfoVersion=0.11.0.0
DefaultDirName={localappdata}\Programs\XandMeEqualizer
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=installer
OutputBaseFilename=SONELIS-0.11.0-Preview
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
[Files]
Source: "assets\landscapes\*.jpg"; DestDir: "{app}\landscapes"; Flags: ignoreversion
Source: "dist\XandMe Equalizer.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "dist\LICENSE-Lucide.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "dist\XandMe-OBS.lua"; DestDir: "{app}"; Flags: ignoreversion
Source: "tools\rvc\*.cmd"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\*.py"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\RESOURCE-AND-DIRECTMIC.md"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
Source: "tools\rvc\RVC.md"; DestDir: "{app}\tools\rvc"; Flags: ignoreversion
[Icons]
Name: "{userprograms}\SONELIS"; Filename: "{app}\XandMe Equalizer.exe"; WorkingDir: "{app}"; IconFilename: "{app}\XandMe Equalizer.exe"
Name: "{userdesktop}\SONELIS"; Filename: "{app}\XandMe Equalizer.exe"; WorkingDir: "{app}"; IconFilename: "{app}\XandMe Equalizer.exe"

[Code]
// Remove only a legacy link that resolves to this exact installed program.
// A link to an older backup or a user's unrelated shortcut is preserved.
procedure RemoveLegacyLink(const LinkPath, TargetPath: String);
var
  Shell, Link: Variant;
begin
  if not FileExists(LinkPath) then exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Link := Shell.CreateShortcut(LinkPath);
    if CompareText(Link.TargetPath, TargetPath) = 0 then
      if not DeleteFile(LinkPath) then Log('Could not remove legacy shortcut: ' + LinkPath);
  except
    Log('Legacy shortcut left unchanged: ' + LinkPath);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then begin
    RemoveLegacyLink(ExpandConstant('{userprograms}\XandMe Equalizer.lnk'), ExpandConstant('{app}\XandMe Equalizer.exe'));
    RemoveLegacyLink(ExpandConstant('{userprograms}\XandMe EQ.lnk'), ExpandConstant('{app}\XandMe Equalizer.exe'));
    RemoveLegacyLink(ExpandConstant('{userdesktop}\XandMe Equalizer.lnk'), ExpandConstant('{app}\XandMe Equalizer.exe'));
    RemoveLegacyLink(ExpandConstant('{userdesktop}\XandMe EQ.lnk'), ExpandConstant('{app}\XandMe Equalizer.exe'));
  end;
end;
