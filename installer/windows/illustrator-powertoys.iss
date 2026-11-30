; Illustrator PowerToys for Windows: the plug-in into each Illustrator the
; person chooses, the CEP extension for every user, and an uninstaller.
;
; tools/package.mjs stages the files and builds this with Inno Setup 6,
; passing:
;   /DAppVersion=<the full version>      /DNumericVersion=<x.y.z.0>
;   /DStageDir=<dist\stage\windows\illustrator-powertoys>
;   /DOutputDir=<dist>                   /DOutputName=<the file name, no .exe>

#ifndef AppVersion
  #error Build this with tools/package.mjs, which passes AppVersion and the rest
#endif

#define AppName "Illustrator PowerToys"
#define CepId "com.illustratorpowertoys"
#define PluginFile "IllustratorPowerToys.aip"
#define PluginFolder "illustrator-powertoys"

[Setup]
AppId={{6F2C4E1A-9B3D-4C8E-A5F7-2D1B0E9C8A41}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=illustrator-powertoys contributors
AppPublisherURL=https://github.com/jhauga/illustrator-powertoys
AppSupportURL=https://github.com/jhauga/illustrator-powertoys/issues
VersionInfoVersion={#NumericVersion}
VersionInfoProductVersion={#NumericVersion}
VersionInfoTextVersion={#AppVersion}
VersionInfoProductTextVersion={#AppVersion}
DefaultDirName={autopf}\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename={#OutputName}
LicenseFile={#StageDir}\LICENSE.txt
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
CloseApplications=no
UninstallDisplayName={#AppName}
SetupIconFile=illustrator-powertoys.ico
UninstallDisplayIcon={app}\illustrator-powertoys.ico

[Files]
; The plug-in is kept here too: the copies in each Illustrator come from it.
Source: "{#StageDir}\Plug-ins\{#PluginFolder}\{#PluginFile}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "illustrator-powertoys.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\CEP\{#CepId}\*"; DestDir: "{commoncf32}\Adobe\CEP\extensions\{#CepId}"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf32}\Adobe\CEP\extensions\{#CepId}"
Type: files; Name: "{app}\installed-into.txt"

[Code]
const
  UninstallKey = 'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall';
  // The versions tested: checked at the start. Any other is offered as not tested.
  Tested2026 = 'Adobe Illustrator 2026';
  Tested2027 = 'Adobe Illustrator 2027';
  IntoList = '{app}\installed-into.txt';

var
  Names, Paths: TArrayOfString;
  Tested: array of Boolean;
  Choice: TInputOptionWizardPage;

function IllustratorRunning(): Boolean;
begin
  Result := FindWindowByClassName('illustrator') <> 0;
end;

procedure Remember(const Name, Path: String);
var
  I, N: Integer;
begin
  for I := 0 to GetArrayLength(Paths) - 1 do
    if CompareText(Paths[I], Path) = 0 then Exit;
  N := GetArrayLength(Paths);
  SetArrayLength(Names, N + 1);
  SetArrayLength(Paths, N + 1);
  SetArrayLength(Tested, N + 1);
  Names[N] := Name;
  Paths[N] := Path;
  Tested[N] := (CompareText(Name, Tested2026) = 0) or (CompareText(Name, Tested2027) = 0);
end;

// Illustrator's own uninstall entries (ILST_...) name each version and where
// it is; the usual folder is the fallback.
procedure FindIn(const Root: Integer);
var
  Keys: TArrayOfString;
  I: Integer;
  Name, Path: String;
begin
  if not RegGetSubkeyNames(Root, UninstallKey, Keys) then Exit;
  for I := 0 to GetArrayLength(Keys) - 1 do
    if Pos('ILST_', Keys[I]) = 1 then
      if RegQueryStringValue(Root, UninstallKey + '\' + Keys[I], 'DisplayName', Name) and
         RegQueryStringValue(Root, UninstallKey + '\' + Keys[I], 'InstallLocation', Path) then
      begin
        Path := RemoveBackslashUnlessRoot(Path);
        if (Pos('Adobe Illustrator 20', Name) = 1) and DirExists(Path + '\Plug-ins') then
          Remember(Name, Path);
      end;
end;

procedure FindIllustrators();
var
  Fallback: String;
begin
  FindIn(HKLM64);
  FindIn(HKLM32);
  Fallback := ExpandConstant('{commonpf64}\Adobe\') + Tested2026;
  if DirExists(Fallback + '\Plug-ins') then Remember(Tested2026, Fallback);
  Fallback := ExpandConstant('{commonpf64}\Adobe\') + Tested2027;
  if DirExists(Fallback + '\Plug-ins') then Remember(Tested2027, Fallback);
end;

function InitializeSetup(): Boolean;
begin
  Result := False;
  if IllustratorRunning() then
  begin
    MsgBox('Illustrator is running. Quit it, then run setup again.', mbError, MB_OK);
    Exit;
  end;
  FindIllustrators();
  if GetArrayLength(Paths) = 0 then
  begin
    MsgBox('No Adobe Illustrator was found. Install Illustrator 2026 or 2027 first.', mbError, MB_OK);
    Exit;
  end;
  Result := True;
end;

procedure InitializeWizard();
var
  I: Integer;
  Caption: String;
begin
  Choice := CreateInputOptionPage(wpLicense, 'Illustrator', 'Which Illustrator should PowerToys be added to?',
    'Choose one or more. PowerToys is tested with Illustrator 2026 (version 30) and works with 2027 (version 31).', False, False);
  for I := 0 to GetArrayLength(Paths) - 1 do
  begin
    Caption := Names[I] + '   (' + Paths[I] + ')';
    if not Tested[I] then Caption := Caption + '   not tested';
    Choice.Add(Caption);
    Choice.Values[I] := Tested[I];
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  I: Integer;
begin
  Result := True;
  if CurPageID = Choice.ID then
  begin
    Result := False;
    for I := 0 to GetArrayLength(Paths) - 1 do
      if Choice.Values[I] then Result := True;
    if not Result then MsgBox('Choose at least one Illustrator.', mbError, MB_OK);
  end;
end;

function PluginDir(const Illustrator: String): String;
begin
  Result := Illustrator + '\Plug-ins\{#PluginFolder}';
end;

procedure RemoveCopy(const Dir: String);
begin
  DeleteFile(Dir + '\{#PluginFile}');
  RemoveDir(Dir);
end;

// Copies the plug-in into each chosen Illustrator, takes it out of any the
// last install chose and this one did not, and keeps the list for the
// uninstaller.
procedure CurStepChanged(CurStep: TSetupStep);
var
  I, J, N: Integer;
  Before, Chosen: TArrayOfString;
  Dir: String;
  Kept: Boolean;
begin
  if CurStep <> ssPostInstall then Exit;
  N := 0;
  for I := 0 to GetArrayLength(Paths) - 1 do
    if Choice.Values[I] then
    begin
      Dir := PluginDir(Paths[I]);
      if not ForceDirectories(Dir) or
         not FileCopy(ExpandConstant('{app}\{#PluginFile}'), Dir + '\{#PluginFile}', False) then
        MsgBox('PowerToys could not be copied into ' + Dir + '.', mbError, MB_OK)
      else
      begin
        SetArrayLength(Chosen, N + 1);
        Chosen[N] := Dir;
        N := N + 1;
      end;
    end;
  if LoadStringsFromFile(ExpandConstant(IntoList), Before) then
    for I := 0 to GetArrayLength(Before) - 1 do
    begin
      Kept := False;
      for J := 0 to N - 1 do
        if CompareText(Before[I], Chosen[J]) = 0 then Kept := True;
      if not Kept and (Before[I] <> '') then RemoveCopy(Before[I]);
    end;
  SaveStringsToFile(ExpandConstant(IntoList), Chosen, False);
end;

function InitializeUninstall(): Boolean;
begin
  Result := not IllustratorRunning();
  if not Result then MsgBox('Illustrator is running. Quit it, then uninstall again.', mbError, MB_OK);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Dirs: TArrayOfString;
  I: Integer;
begin
  if CurUninstallStep <> usUninstall then Exit;
  if LoadStringsFromFile(ExpandConstant(IntoList), Dirs) then
    for I := 0 to GetArrayLength(Dirs) - 1 do
      if Dirs[I] <> '' then RemoveCopy(Dirs[I]);
  if not UninstallSilent() and
     (MsgBox('Also remove your PowerToys settings and logs?' + #13#10#13#10 +
       'They are kept unless you choose Yes.', mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES) then
  begin
    DelTree(ExpandConstant('{userappdata}\illustrator-powertoys'), True, True, True);
    DelTree(ExpandConstant('{localappdata}\illustrator-powertoys'), True, True, True);
  end;
end;
