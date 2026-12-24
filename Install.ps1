[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameDir,
    [string]$VgmstreamCli,
    [string]$VgmstreamArchive,
    [switch]$NoSpeakerAudio
)
. (Join-Path $PSScriptRoot 'tools\ModFiles.ps1')
$root = Resolve-DriverRoot $GameDir
Assert-GameClosed
if ($NoSpeakerAudio -and ($VgmstreamCli -or $VgmstreamArchive)) { throw 'Choose audio extraction or -NoSpeakerAudio, not both.' }
if ($VgmstreamCli -and $VgmstreamArchive) { throw 'Choose one decoder input.' }
$bin = Join-Path $PSScriptRoot 'bin'
$hashes = Get-PackageHashes $bin
$mod = Join-Path $root 'DriverDualSense'
$assets = Join-Path $mod 'assets'
$audio = Join-Path $assets 'original-audio'
$logs = Join-Path $mod 'logs'
foreach ($dir in @($mod,$assets,$audio,$logs)) { Assert-Directory $dir }
$cfg = Join-Path $mod 'DriverDualSense.ini'
$state = Join-Path $mod 'installed.sha256.json'
Assert-File $cfg ''
Assert-File $state ''
if (Test-Path -LiteralPath $state) {
    $old = Get-Content -LiteralPath $state -Raw | ConvertFrom-Json
    foreach ($name in $PackageNames) {
        if ([string]$old.$name -ne $hashes[$name]) {
            throw 'Different installed manifest. Uninstall the earlier release with its own Uninstall.ps1 before installing this release. Settings are retained.'
        }
    }
}
$targets = @{
    'xinput1_3.dll' = Join-Path $root 'xinput1_3.dll'
    'dinput8.dll' = Join-Path $root 'dinput8.dll'
    'DualSenseSettings.exe' = Join-Path $mod 'DualSenseSettings.exe'
}
foreach ($name in $PackageNames) {
    $source = Join-Path $bin $name
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Package file missing: $name" }
    Assert-File $source $hashes[$name]
    Assert-File $targets[$name] $hashes[$name]
}
$defaultIni = Join-Path $PSScriptRoot 'DriverDualSense.ini'
if (-not (Test-Path -LiteralPath $defaultIni -PathType Leaf)) { throw 'Default config missing.' }
# Optional extraction, strictly from this user's local game.
$audioReady = $false
if (-not $NoSpeakerAudio) {
    $extractor = Join-Path $PSScriptRoot 'tools\Extract-OriginalAudio.ps1'
    if ($VgmstreamCli -or $VgmstreamArchive) {
        try { & $extractor -GameDir $root -OutputDir $audio -VgmstreamCli $VgmstreamCli -VgmstreamArchive $VgmstreamArchive; $audioReady = $true } catch { Write-Warning ("Optional speaker extraction failed; installing without it: " + $_.Exception.Message) }
    } else {
        # The extractor returns immediately if all seven files are verified.
        try { & $extractor -GameDir $root -OutputDir $audio; $audioReady = $true }
        catch {
            if ($_.Exception.Message -like 'Supply verified vgmstream*') {
                Write-Warning 'No decoder supplied: installing without original speaker audio. You can add it later with the extractor.'
            } else { Write-Warning ("Optional speaker extraction failed; installing without it: " + $_.Exception.Message) }
        }
    }
}
# Write only new files; never replace an existing configuration or DLL.
Assert-GameClosed
foreach ($dir in @($mod,$logs)) { $null = New-Item -ItemType Directory -Path $dir -Force }
if (-not (Test-Path -LiteralPath $cfg)) {
    $text = Get-Content -LiteralPath $defaultIni -Raw
    if (-not $audioReady) { $text = $text -replace '(?m)^SpeakerEffects=1\s*$','SpeakerEffects=0' }
    $bytes = [Text.Encoding]::ASCII.GetBytes($text)
    $stream = [IO.File]::Open($cfg,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    try { $stream.Write($bytes,0,$bytes.Length) } finally { $stream.Dispose() }
} elseif (-not $audioReady) {
    Write-Warning 'Existing INI was preserved. Original speaker clips may be unavailable; disable SpeakerEffects in the helper if needed.'
}
# Install helper first and proxy DLLs last. If interrupted, a same-release rerun can finish safely.
foreach ($name in @('DualSenseSettings.exe','dinput8.dll','xinput1_3.dll')) {
    Assert-GameClosed
    $target = $targets[$name]
    Assert-File $target $hashes[$name]
    if (-not (Test-Path -LiteralPath $target)) {
        [IO.File]::Copy((Join-Path $bin $name),$target,$false)
    }
    Assert-File $target $hashes[$name]
}
if (-not (Test-Path -LiteralPath $state)) {
    $bytes = [Text.Encoding]::ASCII.GetBytes(($hashes | ConvertTo-Json))
    $stream = [IO.File]::Open($state,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    try { $stream.Write($bytes,0,$bytes.Length) } finally { $stream.Dispose() }
}
Write-Host 'Installed and verified Driver DualSense. Driver.exe unchanged.'
Write-Host 'Settings: pause the game and press Ctrl+F10, then save and restart.'
if (-not $audioReady) { Write-Host 'Speaker audio omitted. Run the extractor separately with a verified decoder, then enable SpeakerEffects.' }
