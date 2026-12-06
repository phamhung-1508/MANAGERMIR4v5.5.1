#ifndef Role
  #error Role must be Master or Agent
#endif
#define Product "PhamHung-" + Role
[Setup]
AppId=PhamHungLink-{#Role}
AppName=PhamHung Link - {#Role}
AppVersion=5.5.1
AppPublisher=PhamHung
DefaultDirName={autopf}\PhamHung Link
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename={#Product}-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no
SetupLogging=yes
#if Role == "Master"
SetupIconFile=..\assets\master.ico
#else
SetupIconFile=..\assets\agent.ico
#endif
UninstallDisplayIcon={app}\{#Product}.exe
InfoBeforeFile=consent.txt
[Files]
Source: "..\build\Release\PhamHung-SetupConfig.exe"; Flags: dontcopy
Source: "..\build\Release\PhamHung-SetupConfig.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\Release\{#Product}.exe"; DestDir: "{app}"; Flags: ignoreversion
#if Role == "Agent"
Source: "..\build\Release\PhamHung-GameUpdate.exe"; DestDir: "{app}"; Flags: ignoreversion
#endif
Source: "..\scripts\*.ps1"; DestDir: "{app}\scripts"; Flags: ignoreversion
Source: "..\vendor\tailscale-amd64.msi"; Flags: dontcopy
Source: "..\HUONG-DAN-V5.4.md"; DestDir: "{app}"; Flags: ignoreversion
[InstallDelete]
Type: files; Name: "{app}\PhamHung-Updater.exe"
[Icons]
Name: "{autoprograms}\PhamHung Link - {#Role}"; Filename: "{app}\{#Product}.exe"; WorkingDir: "{app}"
Name: "{commondesktop}\PhamHung Link - {#Role}"; Filename: "{app}\{#Product}.exe"; WorkingDir: "{app}"
[Code]
const
  VPNReg = 'SOFTWARE\PhamHungLink\VPN';
  ServiceReg = 'SYSTEM\CurrentControlSet\Services\Tailscale';
var
  VPNPage: TInputOptionWizardPage;
  VPNReady, ConfigOK, VPNWarn, HelperExtracted, LANOnly, Uninstalling: Boolean;
  PreviousRole, Summary, HelperDetail: String;

function CLIPath: String;
begin
  Result := ExpandConstant('{pf64}\Tailscale\tailscale.exe');
  if not FileExists(Result) then Result := ExpandConstant('{pf32}\Tailscale\tailscale.exe');
  if not FileExists(Result) then Result := '';
end;
function ServiceExists: Boolean;
begin
  Result := RegKeyExists(HKLM64, ServiceReg);
end;
procedure WarnVPN(const S: String);
begin
  VPNWarn := True;
  Summary := Summary + #13#10 + S;
  Log(S);
end;
procedure InitializeWizard;
var Recovery: Cardinal;
begin
  ConfigOK := False;
  LANOnly := ExpandConstant('{param:LANONLY|0}') = '1';
  PreviousRole := '';
  RegQueryStringValue(HKLM64, VPNReg, 'DedicatedRole', PreviousRole);
  VPNPage := CreateInputOptionPage(wpInfoBefore, 'Tailscale VPN', 'Tuy chon VPN',
    'Khong can Auth Key khi cai dat. Nhap KEY trong Master/Agent neu can VPN. Chi chon VPN rieng neu khong dung Tailscale cho RDP, SSH, exit node hay viec khac.', False, False);
  VPNPage.Add('Cai Tailscale neu chua co (giu nguyen ban cu neu da co)');
  VPNPage.Add('Dung dich vu Tailscale khi dong PhamHung Link (may rieng)');
  VPNPage.Add('Cho phep khoi phuc 4 dich vu Windows can cho VPN neu bi tat');
  VPNPage.Values[0] := not LANOnly;
  VPNPage.Values[1] := (not WizardSilent) and (PreviousRole = '{#Role}');
  VPNPage.Values[2] := not WizardSilent; { Visible permission, unchecked by user if not desired; never in silent mode. }
#if Role == "Agent"
  VPNPage.Add('Tu phuc hoi VPN khi loi (co the ngat ket noi RDP/SSH qua Tailscale)');
  Recovery := 0;
  if RegQueryDWordValue(HKLM64, VPNReg, 'AgentRecovery38', Recovery) then
    VPNPage.Values[3] := (Recovery = 1) and not WizardSilent
  else VPNPage.Values[3] := not WizardSilent;
#endif
end;
function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := LANOnly and (PageID = VPNPage.ID);
end;
function RunHelper(const Params: String; var Code: Integer): Boolean;
var Output: TExecOutput; I: Integer;
begin
  if not HelperExtracted then begin
    ExtractTemporaryFile('PhamHung-SetupConfig.exe');
    HelperExtracted := True;
  end;
  HelperDetail := '';
  Code := -1;
  WizardForm.StatusLabel.Caption := 'Configuring: ' + Params;
  Log('Setup helper: ' + Params);
  Result := ExecAndCaptureOutput(ExpandConstant('{tmp}\PhamHung-SetupConfig.exe'), Params, '', SW_HIDE, ewWaitUntilTerminated, Code, Output);
  if Result then begin
    for I := 0 to GetArrayLength(Output.StdOut)-1 do Log(Output.StdOut[I]);
    for I := 0 to GetArrayLength(Output.StdErr)-1 do begin
      Log(Output.StdErr[I]);
      if Length(HelperDetail) < 500 then HelperDetail := HelperDetail + ' ' + Output.StdErr[I];
    end;
  end;
  Log('Setup helper exit: ' + IntToStr(Code));
  if Code = 124 then HelperDetail := ' Setup helper timed out; check the Windows services and setup log.';
end;
function PrepareVPNDependencies: Boolean;
var Code: Integer;
begin
  Result := RunHelper('vpn-check', Code) and (Code = 0);
  if Result then Exit;
  if VPNPage.Values[2] and not WizardSilent then begin
    { Explicit permission on the wizard page; only the four fixed dependencies. }
    Result := RunHelper('vpn-repair', Code) and (Code = 0);
    if Result then Result := RunHelper('vpn-check', Code) and (Code = 0);
  end;
  if not Result then WarnVPN('VPN dependencies not ready. Enable DNS Client, IP Helper, Network List Service and WinHTTP Web Proxy Auto-Discovery if permitted. ' + HelperDetail + ' LAN installation continues.');
end;
function PrepareToInstall(var NeedsRestart: Boolean): String;
var Code: Integer; Params, LogFile: String;
begin
  Result := '';
  if CompareText(ExpandConstant('{app}'), ExpandConstant('{autopf}\PhamHung Link')) <> 0 then begin
    Result := 'Use the default protected installation directory.'; Exit;
  end;
  if not RunHelper('protect {#Role}', Code) or (Code <> 0) then begin
    Result := 'Cannot secure installation directory. Error: ' + IntToStr(Code) + HelperDetail; Exit;
  end;
  if LANOnly then begin Log('LAN-only installation; Tailscale left unchanged.'); Exit; end;
  VPNReady := ServiceExists and (CLIPath <> '');
  if VPNReady then begin
    Log('Existing Tailscale detected; skip MSI.');
    if VPNPage.Values[0] then begin
      if not PrepareVPNDependencies then Log('Existing VPN dependency check failed; existing installation kept.');
    end;
    Exit;
  end;
  if ServiceExists or (CLIPath <> '') then begin
    WarnVPN('Existing or incomplete Tailscale found. Kept unchanged; LAN remains available.'); Exit;
  end;
  if not VPNPage.Values[0] then begin Log('VPN installation skipped. LAN remains available.'); Exit; end;
  if not PrepareVPNDependencies then Exit;
  ExtractTemporaryFile('tailscale-amd64.msi');
  LogFile := ExpandConstant('{localappdata}\PhamHungLink-tailscale-msi.log');
  Params := '/i "' + ExpandConstant('{tmp}\tailscale-amd64.msi') + '" /qn /norestart /L*V "' + LogFile + '" TS_NOLAUNCH=1';
  if not Exec(ExpandConstant('{sys}\msiexec.exe'), Params, '', SW_HIDE, ewWaitUntilTerminated, Code) then Code := -1;
  if Code = 1618 then begin
    Log('Windows Installer busy; retry once after 5 seconds.'); Sleep(5000);
    LogFile := ExpandConstant('{localappdata}\PhamHungLink-tailscale-msi-retry.log');
    Params := '/i "' + ExpandConstant('{tmp}\tailscale-amd64.msi') + '" /qn /norestart /L*V "' + LogFile + '" TS_NOLAUNCH=1';
    if not Exec(ExpandConstant('{sys}\msiexec.exe'), Params, '', SW_HIDE, ewWaitUntilTerminated, Code) then Code := -1;
  end;
  VPNReady := ServiceExists and (CLIPath <> '');
  if (Code = 3010) or (Code = 1641) then NeedsRestart := True;
  if ((Code <> 0) and (Code <> 3010) and (Code <> 1641)) or not VPNReady then
    WarnVPN('Tailscale MSI result: ' + IntToStr(Code) + '. Log: ' + LogFile + '. LAN installation continues.');
end;
function SetStart(const Mode: String): Boolean;
var Code: Integer;
begin
  if Uninstalling then
    Result := Exec(ExpandConstant('{app}\PhamHung-SetupConfig.exe'), 'vpn-start ' + Mode, '', SW_HIDE, ewWaitUntilTerminated, Code) and (Code = 0)
  else Result := RunHelper('vpn-start ' + Mode, Code) and (Code = 0);
end;
procedure RestoreStart;
var N: Cardinal; Mode: String;
begin
  N := 2; RegQueryDWordValue(HKLM64, VPNReg, 'PreviousStart', N);
  Mode := 'auto'; if N = 3 then Mode := 'demand'; if N = 4 then Mode := 'disabled';
  if not ServiceExists or SetStart(Mode) then begin
    RegDeleteValue(HKLM64, VPNReg, 'DedicatedRole'); RegDeleteValue(HKLM64, VPNReg, 'PreviousStart');
  end else WarnVPN('Could not restore Tailscale startup mode. Check Services.');
end;
procedure ConfigureVPN;
var N: Cardinal;
begin
  if WizardSilent then Exit;
  if not VPNPage.Values[1] then begin if PreviousRole = '{#Role}' then RestoreStart; Exit; end;
  if not VPNReady then begin WarnVPN('Dedicated VPN not configured because Tailscale is unavailable.'); Exit; end;
  if (PreviousRole <> '') and (PreviousRole <> '{#Role}') then begin WarnVPN('Another role manages VPN; shared VPN kept unchanged.'); Exit; end;
  if not RegQueryDWordValue(HKLM64, ServiceReg, 'Start', N) then begin WarnVPN('Cannot read Tailscale startup type.'); Exit; end;
  if N = 4 then begin WarnVPN('Tailscale is disabled by administrator; unchanged.'); Exit; end;
  if PreviousRole = '' then begin
    if not RegWriteDWordValue(HKLM64, VPNReg, 'PreviousStart', N) then begin WarnVPN('Cannot save previous VPN startup type.'); Exit; end;
  end;
  if not SetStart('demand') then begin WarnVPN('Cannot set Tailscale to Manual.'); Exit; end;
  if not RegWriteStringValue(HKLM64, VPNReg, 'DedicatedRole', '{#Role}') then begin RestoreStart; WarnVPN('Cannot save VPN preference.'); end;
end;
#if Role == "Agent"
procedure ConfigureAgent;
var Code: Integer; Cmd: String;
begin
  Cmd := 'agent-task';
  if not WizardSilent then Cmd := 'agent-task-start';
  if not RunHelper(Cmd, Code) then RaiseException('Cannot launch native Agent task helper: ' + IntToStr(Code));
  if Code = 3 then begin
    Log('Agent task registered; immediate launch failed. Use Desktop shortcut. ' + HelperDetail);
    if not WizardSilent then MsgBox('Agent task registered. Open Agent from the Desktop shortcut. ' + HelperDetail, mbInformation, MB_OK);
  end else if Code <> 0 then RaiseException('Agent task registration failed: ' + IntToStr(Code) + HelperDetail);
end;
#endif
procedure VerifyVPN;
var Code: Integer;
begin
  if not VPNReady then Exit;
  { Read the local adapter via the time-bounded native helper; no blocking CLI RPC. }
  if not RunHelper('vpn-ip', Code) or (Code <> 0) then
    Log('Tailscale IPv4 not ready. Optional VPN Auth Key can be entered in Master or Agent after setup. LAN remains available.')
  else Log('Tailscale adapter has local IPv4; end-to-end VPN not verified.');
end;
procedure CurStepChanged(CurStep: TSetupStep);
var Code: Integer; Stage: String;
begin
  if CurStep <> ssPostInstall then Exit;
  Code := -1; Stage := 'protect';
  try
    if not RunHelper('protect {#Role}', Code) or (Code <> 0) then RaiseException('Installation ACL error: ' + IntToStr(Code) + HelperDetail);
    if not LANOnly then begin
      try ConfigureVPN; VerifyVPN; except WarnVPN('Optional VPN configuration failed: ' + GetExceptionMessage); end;
    end;
#if Role == "Agent"
    if not WizardSilent then begin
      if VPNPage.Values[3] then begin
        if not RegWriteDWordValue(HKLM64, VPNReg, 'AgentRecovery38', 1) then WarnVPN('Cannot save VPN recovery preference.');
      end else if not RegWriteDWordValue(HKLM64, VPNReg, 'AgentRecovery38', 0) then WarnVPN('Cannot save VPN recovery preference.');
    end;
    Stage := 'agent-task'; ConfigureAgent;
#else
    Stage := 'firewall';
    if not RunHelper('firewall', Code) then RaiseException('Cannot launch firewall configuration.');
    if Code = 2 then WarnVPN('LAN firewall configured; VPN rule will be retried automatically when Master is running. Use the network check button if needed.')
    else if Code <> 0 then RaiseException('Firewall configuration failed: ' + IntToStr(Code) + HelperDetail);
#endif
    ConfigOK := True;
    if VPNWarn and not WizardSilent then MsgBox('PhamHung Link installed. VPN warning; LAN remains available.' + Summary, mbInformation, MB_OK);
    if not WizardSilent then begin
#if Role == "Master"
      if not Exec(ExpandConstant('{app}\{#Product}.exe'), '', ExpandConstant('{app}'), SW_SHOW, ewNoWait, Code) then Log('Open Master from desktop shortcut.');
#else
      { If the old task was disabled, the user can open the shortcut manually. }
#endif
    end;
  except
    Summary := Summary + #13#10 + 'Configuration FAILED [' + Stage + ']: ' + GetExceptionMessage + ' (helper exit ' + IntToStr(Code) + ')' + HelperDetail;
    Log(Summary);
    if not WizardSilent then MsgBox(Summary, mbError, MB_OK);
  end;
end;
procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpFinished then begin
    if not ConfigOK then WizardForm.FinishedLabel.Caption := 'Installation incomplete. Configuration failed. See setup log. Desktop shortcut was installed, but automatic startup or firewall may not be ready.' + Summary
    else if VPNWarn then WizardForm.FinishedLabel.Caption := 'PhamHung Link installed. VPN warning: LAN remains available.' + Summary;
  end;
end;
function GetCustomSetupExitCode: Integer;
begin
  Result := 0; if not ConfigOK then Result := 1;
end;
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var Code: Integer; R: String;
begin
  if CurUninstallStep <> usUninstall then Exit;
  if RegQueryStringValue(HKLM64, VPNReg, 'DedicatedRole', R) and (R = '{#Role}') then begin
    { Uninstaller uses the installed helper; no temporary Setup extraction. }
    Uninstalling := True;
    RestoreStart;
  end;
#if Role == "Agent"
  Exec(ExpandConstant('{sys}\schtasks.exe'), '/Delete /TN PhamHungLink-Agent /F', '', SW_HIDE, ewWaitUntilTerminated, Code);
#else
  Exec(ExpandConstant('{app}\PhamHung-SetupConfig.exe'), 'remove-firewall', '', SW_HIDE, ewWaitUntilTerminated, Code);
#endif
end;
