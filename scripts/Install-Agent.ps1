#Requires -RunAsAdministrator
[CmdletBinding()]
param([string]$ExePath = (Join-Path $PSScriptRoot '..\PhamHung-Agent.exe'), [switch]$InstallerApproved)
$ErrorActionPreference = 'Stop'
$identity = [Security.Principal.WindowsIdentity]::GetCurrent().Name
$install = Join-Path $env:ProgramFiles 'PhamHung Link'
$apps = Join-Path $install 'Apps'
if (-not (Test-Path -LiteralPath $ExePath -PathType Leaf)) { throw 'PhamHung-Agent.exe not found. Specify -ExePath.' }
if (Get-Process -Name 'PhamHung-Agent' -ErrorAction SilentlyContinue) { throw 'Close PhamHung-Agent before installing/updating.' }
Write-Host "Administrator account: $identity"
Write-Host 'This will install a visible logon task with highest privileges and restart-on-failure.'
if (-not $InstallerApproved -and (Read-Host 'Type INSTALL to approve') -cne 'INSTALL') { throw 'Cancelled.' }
foreach ($p in @($install,$apps)) {
  if (Test-Path -LiteralPath $p) {
    if ((Get-Item -LiteralPath $p -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Reparse point not allowed: $p" }
  } else { New-Item -ItemType Directory -Path $p | Out-Null }
}
# Protect the installation directory; use SID strings independent of Windows language.
& icacls.exe $install /inheritance:r /grant:r '*S-1-5-18:(OI)(CI)F' '*S-1-5-32-544:(OI)(CI)F' '*S-1-5-32-545:(OI)(CI)RX'
if ($LASTEXITCODE -ne 0) { throw 'Could not secure install directory.' }
foreach ($p in @($install,$apps)) {
  & icacls.exe $p /setowner '*S-1-5-32-544'
  if ($LASTEXITCODE -ne 0) { throw 'Could not set directory owner.' }
}
# Existing directories may have explicit ACEs. Refuse an unexpected root ACL.
$allowed = @('S-1-5-18','S-1-5-32-544','S-1-5-32-545')
foreach ($p in @($install,$apps)) {
  $acl = Get-Acl -LiteralPath $p
  foreach ($ace in $acl.Access) {
    $sid = $ace.IdentityReference.Translate([Security.Principal.SecurityIdentifier]).Value
    # Standard Users must never be able to modify elevated binaries or their directory.
    if ($sid -notin $allowed -or ($sid -eq 'S-1-5-32-545' -and $ace.AccessControlType -eq 'Allow' -and ([int64]$ace.FileSystemRights -band 0xD0156))) { throw "Unexpected access rule on $p; fix the ACL before retrying." }
  }
}
$dest = Join-Path $install 'PhamHung-Agent.exe'
if ((Test-Path -LiteralPath $dest) -and ((Get-Item -LiteralPath $dest -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Destination is a reparse point.' }
if ((Resolve-Path -LiteralPath $ExePath).Path -ne $dest) { Copy-Item -LiteralPath $ExePath -Destination $dest -Force }
& icacls.exe $dest /reset
if ($LASTEXITCODE -ne 0) { throw 'Could not reset the executable ACL.' }
& icacls.exe $dest /setowner '*S-1-5-32-544'
if ($LASTEXITCODE -ne 0) { throw 'Could not set the executable owner.' }
$action = New-ScheduledTaskAction -Execute (Join-Path $install 'PhamHung-Agent.exe') -WorkingDirectory $install
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $identity
$principal = New-ScheduledTaskPrincipal -UserId $identity -LogonType Interactive -RunLevel Highest
$settings = New-ScheduledTaskSettingsSet -RestartCount 99 -RestartInterval (New-TimeSpan -Minutes 1) -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances IgnoreNew -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable
Register-ScheduledTask -TaskName 'PhamHungLink-Agent' -Action $action -Trigger $trigger -Principal $principal -Settings $settings -Description 'Visible PhamHung Link Agent, approved by the local administrator' -Force | Out-Null
Start-ScheduledTask -TaskName 'PhamHungLink-Agent'
Write-Host "Installed. Put approved XT/TINKER installations (not only EXE files) in $apps."
