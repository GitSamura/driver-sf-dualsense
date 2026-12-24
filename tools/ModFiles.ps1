# Shared path and ownership checks for installer/uninstaller.
$ErrorActionPreference = 'Stop'
$PackageNames = @('xinput1_3.dll','dinput8.dll','DualSenseSettings.exe')
function Resolve-DriverRoot([string]$GameDir) {
    $root = (Resolve-Path -LiteralPath $GameDir).ProviderPath
    if (-not (Get-Item -LiteralPath $root).PSIsContainer) { throw 'GameDir is not a directory.' }
    $driver = Join-Path $root 'Driver.exe'
    if (-not (Test-Path -LiteralPath $driver -PathType Leaf)) { throw 'Driver.exe not found in GameDir.' }
    # Accept PE32 x86 builds; compatibility of native observers is checked at runtime.
    Assert-File $driver ''
    $stream = [IO.File]::Open($driver,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
    $reader = New-Object IO.BinaryReader($stream)
    try {
        if ($stream.Length -lt 256 -or $reader.ReadUInt16() -ne 0x5A4D) { throw 'Driver.exe is not a valid Windows executable.' }
        $stream.Position = 60
        $pe = $reader.ReadInt32()
        if ($pe -lt 64 -or [long]$pe + 26 -gt $stream.Length) { throw 'Invalid executable header.' }
        $stream.Position = $pe
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x14C) { throw 'Driver.exe must be an x86 Windows executable.' }
        $stream.Position = $pe + 24
        if ($reader.ReadUInt16() -ne 0x10B) { throw 'Driver.exe must be PE32.' }
    } finally { $reader.Dispose() }
    return $root
}
function Assert-GameClosed {
    if (Get-Process -Name Driver -ErrorAction SilentlyContinue) { throw 'Close Driver San Francisco before running this script.' }
}
function Assert-Directory([string]$Path) {
    if (Test-Path -LiteralPath $Path) {
        $item = Get-Item -LiteralPath $Path -Force
        if (-not $item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Not an ordinary directory: $Path"
        }
    }
}
function Assert-File([string]$Path,[string]$Hash) {
    if (Test-Path -LiteralPath $Path) {
        $item = Get-Item -LiteralPath $Path -Force
        if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Not an ordinary file: $Path" }
        if ($Hash -and (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Hash) {
            throw "Foreign or modified file: $Path. Not overwritten or removed."
        }
    }
}
function Get-PackageHashes([string]$BinDir) {
    $manifestPath = Join-Path $BinDir 'SHA256SUMS.json'
    if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) { throw 'Build binaries and SHA256SUMS.json are required. Run Build.ps1 or use the release ZIP.' }
    $obj = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $hashes = @{}
    foreach ($name in $PackageNames) {
        $hash = [string]$obj.$name
        if ($hash -notmatch '^[A-Fa-f0-9]{64}$') { throw "Invalid package hash: $name" }
        $hashes[$name] = $hash.ToUpperInvariant()
    }
    return $hashes
}
