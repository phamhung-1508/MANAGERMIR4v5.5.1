#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
if ((Read-Host 'Type REMOVE to remove the PhamHungLink-Agent scheduled task') -cne 'REMOVE') { return }
$task = Get-ScheduledTask -TaskName 'PhamHungLink-Agent' -ErrorAction SilentlyContinue
if ($task) { Stop-ScheduledTask -TaskName 'PhamHungLink-Agent' -ErrorAction SilentlyContinue; Unregister-ScheduledTask -TaskName 'PhamHungLink-Agent' -Confirm:$false }
Write-Host 'Task removed. Close the visible Agent if it is still open. App files and config were intentionally retained.'
Write-Host 'To remove config, an Administrator can delete HKLM\Software\PhamHungLink\Agent manually.'
