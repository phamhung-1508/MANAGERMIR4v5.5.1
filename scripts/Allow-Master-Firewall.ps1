#Requires -RunAsAdministrator
[CmdletBinding()]
param([string]$ExePath = (Join-Path $PSScriptRoot '..\PhamHung-Master.exe'), [switch]$InstallerApproved)
$ErrorActionPreference = 'Stop'
$program = (Resolve-Path -LiteralPath $ExePath).Path
if (-not $InstallerApproved -and (Read-Host 'Type ALLOW to open TCP 47321 on private LAN and Tailscale for this EXE only') -cne 'ALLOW') { return }
Get-NetFirewallRule -Name 'PhamHungLink-LAN','PhamHungLink-Tailscale' -ErrorAction SilentlyContinue | Remove-NetFirewallRule
New-NetFirewallRule -Name 'PhamHungLink-LAN' -DisplayName 'PhamHung Link LAN' -Direction Inbound -Action Allow -Program $program -Protocol TCP -LocalPort 47321 -Profile Private -RemoteAddress LocalSubnet | Out-Null
# Restrict the VPN rule to the actual Tailscale interface, not all public networks.
$ts = @(Get-NetAdapter | Where-Object { $_.Name -like '*Tailscale*' -or $_.InterfaceDescription -like '*Tailscale*' })
if ($ts.Count) { New-NetFirewallRule -Name 'PhamHungLink-Tailscale' -DisplayName 'PhamHung Link Tailscale' -Direction Inbound -Action Allow -Program $program -Protocol TCP -LocalPort 47321 -Profile Any -InterfaceAlias $ts.Name -RemoteAddress '100.64.0.0/10' | Out-Null }
else { Write-Warning 'No Tailscale adapter detected; install/connect Tailscale and rerun for VPN.' }
Write-Host 'Do not forward this port on your internet router.'
