# RC33 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC32 | DMG RC33 | GBC RC32 | GBC RC33 |
|---|---:|---:|---:|---:|
| Oscillator level | 72.63 | 62.59 | 42.26 | 38.35 |
| ADSR | 77.28 | 68.99 | 43.04 | 48.04 |
| Bass drive | 74.58 | 66.76 | 37.22 | 36 |

The standard regression limits are now 75 ms on DMG and 60 ms on GBC. The GBC ADSR peak rose by 5 ms while the DMG peak fell by 8.29 ms.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

73 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. Two additional scene tests passed. DMG rendering passed 4,224 frames at each of 123, 199 and 240 BPM. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.
