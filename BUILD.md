# Build from source

This project builds 32-bit Windows DLLs and a native Win32 settings utility. No game SDK is required.

1. Download and unpack Zig 0.13.0 from [ziglang.org](https://ziglang.org/download/). For Windows x86_64, the original ZIP tested during development has SHA-256 `D859994725EF9402381E557C60BB57497215682E355204D754EE3DF75EE3C158`.
2. From the repository directory, run:

```powershell
.\Build.ps1 -ZigExe "C:\path\to\zig.exe"
```

The build produces x86 binaries in `bin\` and runs regression tests. The build directory contains only local compiler caches and test outputs; neither directory belongs in Git source history.

To test decoding/playback of the seven original sound assets after extracting them from a legitimate game installation, run:

```powershell
.\Build.ps1 -ZigExe "C:\path\to\zig.exe" -AudioAssetsDirectory "C:\path\to\game\DriverDualSense\assets\original-audio"
```

No audio assets are required to compile the mod. The optional sound test uses only files supplied locally by the user. Source compilation, automated tests, and exact executable-signature checks do not replace testing on physical hardware.

The original game executable is not part of this source repository and is never patched on disk by the mod.

## Packaging

The source repository excludes compiled files, build caches, original game files and extracted audio. The public release ZIP separately contains the precompiled mod's three own binaries and the installation/configuration scripts. Never upload local logs, extracted audio or proprietary game files to GitHub.
