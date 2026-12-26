; iscc /DVersion=0.2.0 /DFiles=<folder with the finished program> setup.iss
[Setup]
AppId={{2B50504E-5953-4C57-9C57-53594E2B2B00}
AppName=Syn++
AppVersion={#Version}
AppPublisher=Brokild
AppPublisherURL=https://peterboggild.github.io/BrokildApps/syn/
DefaultDirName={autopf}\Syn++
DefaultGroupName=Syn++
DisableProgramGroupPage=yes
DisableDirPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=SynPP-Setup
SetupIconFile=app.ico
UninstallDisplayIcon={app}\Syn++.exe
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
WizardStyle=modern
[Files]
Source: "{#Files}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs
[Icons]
Name: "{group}\Syn++"; Filename: "{app}\Syn++.exe"
[Run]
Filename: "{app}\Syn++.exe"; Description: "Start Syn++"; Flags: nowait postinstall skipifsilent
[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\Syn++"
[Code]
{ Syn++ was called Syn Render before, and both want the same connection: the old one is closed and taken away. }
function PrepareToInstall(var NeedsRestart: Boolean): String;
var old: String; r: Integer;
begin
  Result := '';
  old := ExpandConstant('{autopf}\Syn Render\unins000.exe');
  if FileExists(old) then begin
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM SynRender.exe', '', SW_HIDE, ewWaitUntilTerminated, r);
    Sleep(500);
    Exec(old, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, r);
  end;
end;
