[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$GameDir)
. (Join-Path $PSScriptRoot 'tools\ModFiles.ps1')
$root = Resolve-DriverRoot $GameDir
Assert-GameClosed
$mod = Join-Path $root 'DriverDualSense'
Assert-Directory $mod
$hashes = Get-PackageHashes (Join-Path $PSScriptRoot 'bin')
$state = Join-Path $mod 'installed.sha256.json'
Assert-File $state ''
if (Test-Path -LiteralPath $state) {
    $old = Get-Content -LiteralPath $state -Raw | ConvertFrom-Json
    foreach ($name in $PackageNames) {
        if ([string]$old.$name -ne $hashes[$name]) { throw 'Manifest belongs to another release. Nothing removed.' }
    }
}
$targets = @{
    'xinput1_3.dll' = Join-Path $root 'xinput1_3.dll'
    'dinput8.dll' = Join-Path $root 'dinput8.dll'
    'DualSenseSettings.exe' = Join-Path $mod 'DualSenseSettings.exe'
}
# Complete the preflight before removing anything.
foreach ($name in $PackageNames) { Assert-File $targets[$name] $hashes[$name] }
Assert-GameClosed
foreach ($name in $PackageNames) {
    Assert-GameClosed
    Assert-File $targets[$name] $hashes[$name]
    if (Test-Path -LiteralPath $targets[$name]) { Remove-Item -LiteralPath $targets[$name] }
}
if (Test-Path -LiteralPath $state) { Remove-Item -LiteralPath $state }
Write-Host 'Only verified mod binaries removed. INI, logs and locally extracted audio retained, so you can reinstall.'
