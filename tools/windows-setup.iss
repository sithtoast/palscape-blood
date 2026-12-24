; The Windows installer, for Inno Setup 6. tools/setup-windows.sh runs it, with Version, From (the
; folder the zip is made of), Icon and To. It installs for one person, so it needs no administrator.
[Setup]
; What Windows knows the installed program by. Never change it, or updates install a second copy.
AppId={{8E4E57F3-FE90-4CFC-A57B-4F31BF4D7AF3}
AppName=Palscape Blood
AppVersion={#Version}
AppVerName=Palscape Blood {#Version}
AppPublisher=sithtoast
AppPublisherURL=https://github.com/sithtoast/palscape-blood
AppUpdatesURL=https://github.com/sithtoast/palscape-blood/releases/latest
VersionInfoVersion={#Version}
DefaultDirName={autopf}\Palscape Blood
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
DisableWelcomePage=no
DisableDirPage=auto
DisableProgramGroupPage=yes
WizardStyle=modern
SetupIconFile={#Icon}
UninstallDisplayIcon={app}\palscape-blood.exe
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
OutputDir={#To}
OutputBaseFilename=palscape-blood-{#Version}-windows-x86_64-setup

[Messages]
WelcomeLabel2=This installs [name/ver], a Palscape client written in the Blood language.%n%nIt's a proof of concept. Blood is an early pre-alpha, and its authors say its encryption is unaudited, so don't use this for anything that matters yet.
; Keys can't be made again, so they stay, and the person hears where they are.
UninstalledAll=%1 was removed from this PC.%n%nYour settings and encryption keys, and your password if you saved it, are still in %%APPDATA%%\Palscape Blood. Delete that folder if you won't use %1 here again.

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[InstallDelete]
; An older version's files, so none that are gone from this one stay behind.
Type: filesandordirs; Name: "{app}\lib"
Type: filesandordirs; Name: "{app}\licenses"

[Files]
Source: "{#From}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\Palscape Blood"; Filename: "{app}\palscape-blood.exe"
Name: "{autodesktop}\Palscape Blood"; Filename: "{app}\palscape-blood.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\palscape-blood.exe"; Description: "{cm:LaunchProgram,Palscape Blood}"; Flags: nowait postinstall skipifsilent

[Code]
const
  RuntimeUrl = 'https://aka.ms/vs/17/release/vc_redist.x64.exe';

{ Blood's programs need Microsoft's Visual C++ runtime, which most PCs have from something else. }
function RuntimeMissing: Boolean;
begin
#ifdef TestRuntime
  Result := True;
#else
  Result := not FileExists(ExpandConstant('{sys}\vcruntime140.dll'));
#endif
end;

{ Its installer runs as administrator, so only one that Microsoft signed will do. }
function FromMicrosoft(Path: String): Boolean;
var
  Code: Integer;
begin
  Result := Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -ExecutionPolicy Bypass -Command "$s = Get-AuthenticodeSignature -LiteralPath ''' + Path + '''; ' +
    'if ($s.Status -eq ''Valid'' -and $s.SignerCertificate.Subject -match ''(^|, )O=Microsoft Corporation(,|$)'') { exit 0 } else { exit 1 }"',
    '', SW_HIDE, ewWaitUntilTerminated, Code) and (Code = 0);
end;

procedure GetRuntime;
var
  Page: TDownloadWizardPage;
  Path: String;
  Code: Integer;
  Done: Boolean;
begin
  Done := False;
  Page := CreateDownloadPage('Getting Microsoft''s Visual C++ runtime', 'Palscape Blood needs it, and this PC doesn''t have it yet. Windows will ask before it installs.', nil);
  Page.Clear;
  Page.Add(RuntimeUrl, 'vc_redist.x64.exe', '');
  Page.Show;
  try
    try
      Page.Download;
      Path := ExpandConstant('{tmp}\vc_redist.x64.exe');
      if FromMicrosoft(Path) then begin
        Log('The runtime''s installer is signed by Microsoft.');
#ifdef TestRuntime
        Log('A test: not running it.');
        Done := True;
#else
        { 3010 is done but wants a restart, 1638 is that a newer one is there. }
        Done := ShellExec('runas', Path, '/install /passive /norestart', '', SW_SHOW, ewWaitUntilTerminated, Code) and ((Code = 0) or (Code = 3010) or (Code = 1638));
#endif
      end else
        Log('The runtime''s installer isn''t signed by Microsoft.');
    except
      Log(GetExceptionMessage);
    end;
  finally
    Page.Hide;
  end;
  if not Done then
    SuppressibleMsgBox('Microsoft''s Visual C++ runtime wasn''t installed. Palscape Blood will be, but it won''t start until you get the runtime from:' + #13#10#13#10 + RuntimeUrl, mbInformation, MB_OK, IDOK);
end;

function NextButtonClick(PageId: Integer): Boolean;
begin
  if (PageId = wpReady) and RuntimeMissing then GetRuntime;
  Result := True;
end;
