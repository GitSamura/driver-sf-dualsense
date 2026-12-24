[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameDir,
    [string]$OutputDir,
    [string]$VgmstreamArchive,
    [string]$VgmstreamCli
)
$ErrorActionPreference = 'Stop'
# Extract only the seven whitelisted sounds from the user's own game files.
# No game files, decoder or resulting audio are redistributed.
$expected = @{
    '1161792' = @{ WEM = 'EDD2C5D0E7174ECD0277F1EA26BD149260048BDED9D5900600A6EC72DA8F2D23'; WAV = '3060086AC02A9CD2235468EA0A8F383087599FFF271E05748AFCCED39EEC5E55' }
    '95827178' = @{ WEM = '347B2C402DA56A7AADE0EF07DB75A4A150DA16D892CF3A9A621C78E05E23D4BE'; WAV = 'B54B78C06795127C0E6019B197787A6FF5CDC5A1EEE55A31DBC81BF819F39E64' }
    '488147044' = @{ WEM = 'C0AEF3D4332FE481D49D6F7792E1B157E5BD6C177085C628CAF418E312289233'; WAV = 'BA941B6A143E4D9C2064D27D06FEFED375F8FC8B4DDAD7D5DE7226BF1D78DC47' }
    '568675483' = @{ WEM = '9FE2336D25437F0F95E6ADF7AEFA8DEEB065F547928AE1DEC285E1A906F6E081'; WAV = '05E1694F10B7B2E280F5CE3D03B06441E977503BD7F9EE87C1553FD4D7F622DD' }
    '684921399' = @{ WEM = '041EF358768036BF65193BE34570C90F654CADB9AC6656BD45B115884230B3B3'; WAV = '74B1E5509B9FD928B7ED53C3765EDE74C74A99CC7737466E1BAA666DE5EC4234' }
    '859184777' = @{ WEM = '3BFCFE77B899D540DBF1FE7DB4E9C4B5578E0CE311413BB4C7946848489EC897'; WAV = '5AB451F2DDE96544AE500A11750903F6529D28B462FA46C9046CFD1321DADA2D' }
    '1008126052' = @{ WEM = 'DEC149CCA3099B3A93280873C26DB15103D8EAFEDFE206236866E08A0AD38EA2'; WAV = '62143D854890B03AC6E0F289FE66CDC933A3EA68068AAE8A2305A7C7C4117792' }
}
$root = (Resolve-Path -LiteralPath $GameDir).ProviderPath
$pck = Join-Path $root 'media\WWiseDefault.pck'

if (-not $OutputDir) { $OutputDir = Join-Path $root 'DriverDualSense\assets\original-audio' }
$dest = [IO.Path]::GetFullPath($OutputDir)
if (Test-Path -LiteralPath $dest) {
    $outItem = Get-Item -LiteralPath $dest -Force
    if (-not $outItem.PSIsContainer -or ($outItem.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Invalid audio destination.' }
}
$missing = @()
foreach ($id in $expected.Keys) {
    $wav = Join-Path $dest "$id.wav"
    if (Test-Path -LiteralPath $wav) {
        $item = Get-Item -LiteralPath $wav -Force
        if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or (Get-FileHash -LiteralPath $wav -Algorithm SHA256).Hash -ne $expected[$id].WAV) { throw "Conflicting audio file: $wav" }
    } else { $missing += $id }
}
if ($missing.Count -eq 0) { Write-Host 'Seven original audio files already verified.'; return }
if ($VgmstreamArchive -and $VgmstreamCli) { throw 'Choose either -VgmstreamArchive or -VgmstreamCli.' }
if (-not ($VgmstreamArchive -or $VgmstreamCli)) { throw 'Supply verified vgmstream r2168 win64 via -VgmstreamArchive or -VgmstreamCli; see AUDIO-SOURCES.md.' }
$archive = $null
if ($VgmstreamArchive) {
    $archive = (Resolve-Path -LiteralPath $VgmstreamArchive).ProviderPath
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '692D45070852A35C1FA42726AA3C9DE528E44EEC925D37D99B1074256B99A229') {
        throw 'Decoder archive SHA256 mismatch. Use the exact official r2168 win64 archive.'
    }
}
$decoderHashes = @{
    'vgmstream-cli.exe' = '10FB0691538D3133F0115A071F89775FC99F32210B7E5991CFC3C2869247E4B2'
    'avcodec-vgmstream-63.dll' = '047342E36B7F50C9D64E72A9B4B1B18DF86E2FC32D6095A189CA361699DF166F'
    'avformat-vgmstream-63.dll' = '6011518F5614582F14FC412FBF2D5192317B0586BCB8ADFE1995320CB7227A0B'
    'avutil-vgmstream-61.dll' = '216CCD7ED4DBE224219420EFF7D05F62ADF1E94105EEAF3B2B6DF8A63085CAA0'
    'libcelt-0061.dll' = '542254723D9100F91CBF18E41C4AFF80287C22A9859E9E545C413D984DF440AD'
    'libcelt-0110.dll' = 'BFCC51D865BB3B6A2793381BF535F23EC423FEB722B46333FA8556CCDCAFA61A'
    'libmpg123-0.dll' = '018E6833088B3FC7D9A97C3F45ABB5F9F947F7C46DE4F17FDDF423F430FA70FA'
    'libspeex-1.dll' = '04DBC85FCEC6C54671535BF39937A70F2DD040A81AD670A0B84DE6CA17B39BFF'
    'libvorbis.dll' = '5F330A20B19B3C70DC43EEDCC95891E65940FCA04A77155C573EFCDD4C2CA665'
    'swresample-vgmstream-7.dll' = '6DE31A1B0CAF676A6EBFFCEB9F540232DB312773E97108CD93967E8A280DA96E'
}
$tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$stage = Join-Path $tempRoot ('DriverDualSense-audio-' + [Guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $stage
try {
    $extract = Join-Path $stage 'decoder'
    if ($archive) {
        Expand-Archive -LiteralPath $archive -DestinationPath $extract
        $decoders = @(Get-ChildItem -LiteralPath $extract -File -Recurse -Filter 'vgmstream-cli.exe')
        if ($decoders.Count -ne 1) { throw 'Unexpected decoder archive layout.' }
        $decoderDir = $decoders[0].Directory.FullName
    } else {
        $cli = Get-Item -LiteralPath (Resolve-Path -LiteralPath $VgmstreamCli).ProviderPath
        if ($cli.Name -ine 'vgmstream-cli.exe') { throw 'Expected vgmstream-cli.exe.' }
        $decoderDir = $cli.Directory.FullName
    }
    $isolatedDecoder = Join-Path $stage 'verified-decoder'
    $null = New-Item -ItemType Directory -Path $isolatedDecoder
    foreach ($name in $decoderHashes.Keys) {
        $source = Join-Path $decoderDir $name
        if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $decoderHashes[$name]) { throw "Decoder file SHA256 mismatch: $name" }
        $copy = Join-Path $isolatedDecoder $name
        [IO.File]::Copy($source,$copy,$false)
        if ((Get-FileHash -LiteralPath $copy -Algorithm SHA256).Hash -ne $decoderHashes[$name]) { throw "Decoder copy SHA256 mismatch: $name" }
    }
    $decoder = Join-Path $isolatedDecoder 'vgmstream-cli.exe'
    if (-not (Test-Path -LiteralPath $pck -PathType Leaf)) { throw 'WWiseDefault.pck missing.' }
    # AKPK v1 bank table, little endian 24 byte records. Restrict to verified bank.
    $reader = [IO.File]::OpenRead($pck)
    try {
        $br = [IO.BinaryReader]::new($reader)
        $header = $br.ReadBytes(0x1600)
        if ($header.Length -ne 0x1600 -or [Text.Encoding]::ASCII.GetString($header,0,4) -ne 'AKPK' -or [BitConverter]::ToUInt32($header,8) -ne 1) { throw 'Unexpected AKPK header.' }
        $count = [BitConverter]::ToUInt32($header,0x2c)
        if ($count -gt (($header.Length-0x30)/24)) { throw 'Invalid bank table.' }
        $match = @()
        for ($i=0; $i -lt $count; $i++) {
            $off = 0x30 + 24*$i
            if ([BitConverter]::ToUInt32($header,$off) -eq 646625284) {
                $block = [BitConverter]::ToUInt32($header,$off+16)
                $start = [long][BitConverter]::ToUInt32($header,$off+4) * $block
                $len = [BitConverter]::ToUInt64($header,$off+8)
                if ($block -eq 0 -or $len -gt 100000000 -or $len -lt 8 -or $start -lt 0 -or ($start+$len) -gt $reader.Length) { throw 'Invalid bank bounds.' }
                $match += ,@($start,[long]$len)
            }
        }
        if ($match.Count -ne 1) { throw 'Expected UI bank 646625284 not found uniquely.' }
        $pos = [long]$match[0][0]; $end = $pos + [long]$match[0][1]
        $didx = $null; $dataStart = 0; $dataSize = 0
        while ($pos + 8 -le $end) {
            $reader.Position = $pos
            $type = [Text.Encoding]::ASCII.GetString($br.ReadBytes(4))
            $size = $br.ReadUInt32()
            if ($pos + 8 + $size -gt $end) { throw 'Invalid bank chunk bounds.' }
            switch ($type) {
                'DIDX' {
                    if ($null -ne $didx -or $size -gt 1000000 -or $size % 12 -ne 0) { throw 'Invalid DIDX chunk.' }
                    $didx = $br.ReadBytes([int]$size)
                }
                'DATA' {
                    if ($dataStart -ne 0) { throw 'Duplicate DATA chunk.' }
                    $dataStart = $pos + 8; $dataSize = $size
                }
            }
            $pos += 8 + $size
        }
        if ($null -eq $didx -or $dataStart -eq 0) { throw 'DIDX or DATA not found.' }
        $found = @{}
        for ($off=0; $off -lt $didx.Length; $off+=12) {
            $id = [string][BitConverter]::ToUInt32($didx,$off)
            if (-not $expected.ContainsKey($id)) { continue }
            if ($found.ContainsKey($id)) { throw "Duplicate sound ID $id." }
            $relative = [BitConverter]::ToUInt32($didx,$off+4)
            $size = [BitConverter]::ToUInt32($didx,$off+8)
            if ($size -gt 2000000 -or ([long]$relative+$size) -gt $dataSize) { throw "Invalid sound bounds: $id" }
            $reader.Position = $dataStart+$relative
            $content = $br.ReadBytes([int]$size)
            if ($content.Length -ne $size) { throw "Short sound read: $id" }
            $wem = Join-Path $stage "$id.wem"
            [IO.File]::WriteAllBytes($wem,$content)
            if ((Get-FileHash -LiteralPath $wem -Algorithm SHA256).Hash -ne $expected[$id].WEM) { throw "Sound $id differs from tested game build." }
            $found[$id] = $true
        }
        if ($found.Count -ne $expected.Count) { throw 'Could not verify all seven original game sounds.' }
    } finally { $reader.Dispose() }
    foreach ($id in $missing) {
        $wem = Join-Path $stage "$id.wem"; $wav = Join-Path $stage "$id.wav"
        & $decoder -i -o $wav $wem
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $wav -PathType Leaf) -or (Get-FileHash -LiteralPath $wav -Algorithm SHA256).Hash -ne $expected[$id].WAV) { throw "Decoded WAV verification failed: $id" }
    }
    # Publish only verified WAVs; never overwrite existing files.
    $null = New-Item -ItemType Directory -Path $dest -Force
    foreach ($id in $missing) {
        [IO.File]::Copy((Join-Path $stage "$id.wav"),(Join-Path $dest "$id.wav"),$false)
    }
    Write-Host 'Seven original audio files verified.'
} finally {
    # Delete only the newly created temporary work area.
    $resolved = (Resolve-Path -LiteralPath $stage).ProviderPath
    if ([IO.Path]::GetDirectoryName($resolved).TrimEnd('\') -eq $tempRoot.TrimEnd('\') -and [IO.Path]::GetFileName($resolved) -match '^DriverDualSense-audio-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
