# RC32 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC31 | DMG RC32 | GBC RC31 | GBC RC32 |
|---|---:|---:|---:|---:|
| Oscillator level | 73.15 | 72.63 | 42.26 | 42.26 |
| ADSR | 82.71 | 77.28 | 44.26 | 43.04 |
| Bass drive | 74.58 | 74.58 | 37.22 | 37.22 |

Release limits are 90 ms on DMG and 80 ms on GBC. Stretch targets are 75 and 60 ms respectively.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

63 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. Extended DMG checks covered 4,224 frames each at 123, 199 and 240 BPM across 33 editor states. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.
