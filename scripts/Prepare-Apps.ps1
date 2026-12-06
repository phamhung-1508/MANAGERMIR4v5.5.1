#Requires -RunAsAdministrator
# Run after installing trusted XT/TINKER files into the protected directory.
$ErrorActionPreference = 'Stop'
$root = Join-Path $env:ProgramFiles 'PhamHung Link\Apps'
if (-not (Test-Path -LiteralPath $root -PathType Container)) { throw 'Install the Agent first.' }
Write-Host "This will reset permissions inside $root so ordinary users cannot modify elevated apps."
if ((Read-Host 'Type PROTECT to approve') -cne 'PROTECT') { return }
$items = @(Get-Item -LiteralPath $root -Force) + @(Get-ChildItem -LiteralPath $root -Force -Recurse)
foreach ($item in $items) { if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Remove reparse point: $($item.FullName)" } }
& icacls.exe $root /reset /T
if ($LASTEXITCODE -ne 0) { throw 'ACL reset failed.' }
& icacls.exe $root /setowner '*S-1-5-32-544' /T
if ($LASTEXITCODE -ne 0) { throw 'Set owner failed.' }
Write-Host 'Protected. Repeat after updating trusted applications. Store application data outside this folder only if the vendor supports it; never load elevated DLLs or plugins from untrusted writable directories.'
