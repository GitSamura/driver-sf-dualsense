# References and third-party notices

This mod uses independently authored C implementations based on documented Windows APIs and publicly available protocol references. No third-party toolkit binary or game asset is packaged.

- [Microsoft XInput documentation](https://learn.microsoft.com/en-us/windows/win32/xinput/functions)
- [Microsoft WASAPI format and stream initialization](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getmixformat)
- [SDL 2.30.11 DualSense HID reference](https://github.com/libsdl-org/SDL/blob/release-2.30.11/src/joystick/hidapi/SDL_hidapi_ps5.c)
- [Linux hid-playstation](https://github.com/torvalds/linux/blob/master/drivers/hid/hid-playstation.c), consulted for HID output report fields; no Linux driver code incorporated.
- [Nielk1 DualSense trigger reference](https://gist.github.com/Nielk1/6d54cc2c00d2201ccb8c2720ad7538db)
- [DualSense-Audio-Initialization](https://github.com/lopya76/DualSense-Audio-Initialization), consulted for USB speaker routing.
- [wwiser](https://github.com/bnnm/wwiser), consulted for Wwise bank structure.
- [vgmstream r2168](https://github.com/vgmstream/vgmstream/releases/tag/r2168), optional external decoder used for local game audio extraction; not included.
- [Zig](https://ziglang.org/), compiler used to build the x86 Windows binaries; not included.

## Nielk1 trigger reference (MIT)

Copyright (c) 2021-2022 John "Nielk1" Klein

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Game audio is the property of its respective copyright holders and is excluded from distribution. The local extraction process is intended only for the user's own game installation.
