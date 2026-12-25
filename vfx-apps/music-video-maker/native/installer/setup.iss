; iscc /DVersion=0.1.0 /DFiles=<folder with the finished program> setup.iss
[Setup]
AppId={{6C0B7E0E-3D0B-4C57-9C57-52594E52454E}
AppName=Syn Render
AppVersion={#Version}
AppPublisher=Brokild
AppPublisherURL=https://peterboggild.github.io/BrokildApps/syn/
DefaultDirName={autopf}\Syn Render
DefaultGroupName=Syn Render
DisableProgramGroupPage=yes
DisableDirPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Syn-Render-Setup
SetupIconFile=app.ico
UninstallDisplayIcon={app}\SynRender.exe
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
WizardStyle=modern
[Files]
Source: "{#Files}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs
[Icons]
Name: "{group}\Syn Render"; Filename: "{app}\SynRender.exe"
[Run]
Filename: "{app}\SynRender.exe"; Description: "Start Syn Render"; Flags: nowait postinstall skipifsilent
[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\SynRender\clips"
