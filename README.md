# Driver: San Francisco — DualSense Support

[Русский](README.ru.md)

Unofficial Windows mod for the wired Sony DualSense controller.

## Features

- Native USB input, mapped to the game's XInput controls.
- Adaptive triggers driven by vehicle telemetry: throttle, braking and gear changes.
- Enhanced rumble, engine feedback, drift and collision effects.
- Touchpad camera control and dynamic LED lighting.
- Optional original game UI and Shift sounds through the controller speaker.
- English and Russian settings panel with individual effect toggles and intensity controls.

## Installation

1. Download the Windows ZIP from [Releases](https://github.com/GitSamura/driver-sf-dualsense/releases).
2. Extract it and follow [INSTALL.md](INSTALL.md).
3. Connect a standard DualSense with a USB data cable and launch the game.
4. Press **Ctrl+F10** to configure the mod. Restart the game after saving settings.

The optional controller speaker sounds are extracted from your own copy of the game; see [AUDIO-SOURCES.md](AUDIO-SOURCES.md).

## Compatibility

The installer accepts 32-bit Windows game executables without requiring a specific file hash. Advanced telemetry and sound events are activated only when the executable's code and data match a verified layout. Other builds fall back to basic controller input, touchpad camera, lighting and game-generated rumble. Bluetooth and DualSense Edge have not been tested.

If a build runs in compatibility mode, include its game version and the relevant mod log when reporting an issue.

The installer preserves unrelated proxy DLLs, settings and saves. To remove the mod, follow the uninstall instructions in [INSTALL.md](INSTALL.md).

## Build

See [BUILD.md](BUILD.md). C, x86 Windows, Zig 0.13.0.

## License

[MIT](LICENSE) · [Third-party notices](THIRD-PARTY-NOTICES.md)

Driver: San Francisco and DualSense are trademarks of their respective owners. This is an unofficial project.
