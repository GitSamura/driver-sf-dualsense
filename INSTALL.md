# Installation and removal

## Before you start

You need your own installed PC copy of Driver: San Francisco. The installer accepts 32-bit Windows copies of the game. Advanced effects are available on verified game layouts; other builds use compatibility mode. Close the game before installing or uninstalling.

Download the binary release ZIP, extract it, and open PowerShell in the extracted folder. Replace the sample path with the folder that contains your own Driver.exe.

If Windows marks a downloaded script as blocked, read it first and use `Unblock-File -LiteralPath .\Install.ps1` (and the corresponding scripts in `tools\`) only if you trust this release. Do not disable your system's security settings globally.

## Essential mod (no optional speaker audio)

```powershell
.\Install.ps1 -GameDir "C:\Games\Driver - San Francisco" -NoSpeakerAudio
```

Connect a standard DualSense with a USB data cable and launch the game normally. The mod creates its own local `DriverDualSense\` folder next to Driver.exe. Game saves and original files are untouched.

## Optional: install with original controller speaker sounds

Download the official **vgmstream r2168 Windows x64 archive** from [its release page](https://github.com/vgmstream/vgmstream/releases/tag/r2168). The verified archive SHA-256 is:

`692D45070852A35C1FA42726AA3C9DE528E44EEC925D37D99B1074256B99A229`

Then run:

```powershell
.\Install.ps1 -GameDir "C:\Games\Driver - San Francisco" -VgmstreamArchive "C:\Downloads\vgmstream-win64.zip"
```

Alternatively, provide an already unpacked, verified copy:

```powershell
.\Install.ps1 -GameDir "C:\Games\Driver - San Francisco" -VgmstreamCli "C:\Tools\vgmstream\vgmstream-cli.exe"
```

The installer validates the decoder and extracts exactly seven required sounds from your own local `media\WWiseDefault.pck`. It validates the original media and decoded WAV hashes. It does not download the game, upload the assets, or send data to any service.

Already installed without speaker audio? Extract it later, then enable **Controller speaker** in Ctrl+F10 settings and restart:

```powershell
.\tools\Extract-OriginalAudio.ps1 -GameDir "C:\Games\Driver - San Francisco" -VgmstreamArchive "C:\Downloads\vgmstream-win64.zip"
```

The extraction will refuse unexpected media, decoder packages, or conflicting existing files. If extraction fails during installation, the base mod is still installed without speaker audio. Do not upload the WAV or WEM files to GitHub. See [AUDIO-SOURCES.md](AUDIO-SOURCES.md).

## Use and configure

- Press Ctrl+F10 while the game is paused, or run `DriverDualSense\DualSenseSettings.exe` manually.
- Save the changes and restart the game.
- Advanced haptics and speaker play through the DualSense USB audio endpoint, independent of the PC's normal speakers. If that endpoint is absent, basic controller input and compatible physical rumble remain available.
- If the game reports duplicated inputs, try disabling Steam Input specifically for this game.

The release includes a native XInput proxy and a DirectInput wrapper. They are local to the game. If your game directory already contains an unrelated `xinput1_3.dll` or `dinput8.dll`, installation refuses to replace it. Uninstall the conflicting mod using that mod's own instructions first. Do not delete unknown DLLs manually.

## Uninstall

Close the game. Keep the release ZIP that installed the mod, extract the same version if needed and run:

```powershell
.\Uninstall.ps1 -GameDir "C:\Games\Driver - San Francisco"
```

Only matching mod-owned DLLs and the settings helper will be removed. The configuration, logs and locally extracted sound files are retained for future use. The installer will not overwrite another version's files; uninstall that version first.

## Troubleshooting

- If the mod reports compatibility mode, basic input and ordinary game-generated rumble remain available. Report your game build and log if advanced effects are unavailable.
- Keep the controller wired with a USB data cable. USB charging-only cables cannot carry controller input or audio.
- The advanced speaker feature is optional: if its seven assets are missing, the mod does not fabricate replacement audio.
- For troubleshooting only, set `VerboseLogging=1` in the mod INI and restart; detailed logging is off by default. Report issues with your Windows version, controller connection type, game version, and relevant entries from `DriverDualSense\logs\bridge.log`. Review log contents before sharing publicly.
