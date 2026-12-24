# Original speaker audio (not distributed)

This mod optionally uses seven sounds from your legally obtained copy of the game.
No WAVE, WEM, original game files, game data archives, or third-party decoder
binaries are included in this repository or release.

Download the exact official **vgmstream r2168 win64 ZIP** from:
https://github.com/vgmstream/vgmstream/releases/tag/r2168

Archive SHA-256:
692D45070852A35C1FA42726AA3C9DE528E44EEC925D37D99B1074256B99A229

Supply this local ZIP with -VgmstreamArchive, or the extracted
vgmstream-cli.exe with -VgmstreamCli. The extractor verifies the exact
CLI and companion DLL hashes, seven WEM hashes, and all decoded WAV hashes.
Nothing is downloaded by the scripts. A different decoder or game media build
fails safely. The extracted audio remains solely on your computer.

The extractor reads the local Wwise AKPK v1 pack media\WWiseDefault.pck,
bank 646625284 (DIDX/DATA). Only these media IDs are extracted:

| Media ID | Relevant event(s) |
| --- | --- |
| 488147044 | Menu move, 1927068452 |
| 1161792 | Checkpoint/waypoint, 4284969722 / 524343117 |
| 95827178 | Menu select, 4203375351 |
| 859184777 | Menu back, 3063554414 |
| 568675483 | ZAP_ZoomDownEmptyCity_OneShot, 3158429739 |
| 1008126052 | Original shared camera/preview layer; ZAP_ZapOut 295696459 and related events |
| 684921399 | Original possession layer; 4044758991 |

No unrelated media are decoded. The possession layer is one verified original
variant of the game's Wwise random container (not a synthetic sound).
All decoded files must match the independently verified SHA256 values embedded
in tools/Extract-OriginalAudio.ps1.

Install with -VgmstreamArchive or -VgmstreamCli to extract these sounds
locally. Without a decoder (or with -NoSpeakerAudio), a new installation omits speaker sound and disables
SpeakerEffects in the new config; all other effects continue to work.

To add audio later:

    .\tools\Extract-OriginalAudio.ps1 -GameDir "C:\Path\To\Driver San Francisco" -VgmstreamArchive "C:\Downloads\vgmstream-r2168-win64.zip"

Then enable speaker audio from DualSense settings (Ctrl+F10 in-game), save,
and restart. The script does not change your configuration.
