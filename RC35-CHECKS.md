# RC35 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC34 | DMG RC35 | GBC RC34 | GBC RC35 |
|---|---:|---:|---:|---:|
| Oscillator level | 62.59 | 62.59 | 38.35 | 38.35 |
| ADSR | 68.99 | 68.99 | 40.42 | 40.42 |
| Bass drive | 66.76 | 66.76 | 36 | 36 |

The regression ceilings are 75 ms on DMG and 60 ms on GBC. The six measured peaks match RC34. An additional 448 ADSR edits used intervals of 19, 28, 37, 44, 55, 61 and 72 frames. These are control response tests, excluding physical LCD scanout and host audio buffering.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

163 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. The composition test walks all 16 drum positions, checks beat focus on GBC, and checks that playback steps 15 and 16 leave the step readout visible. Extended DMG tests covered 4,224 frames each at 123, 199 and 240 BPM. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.

## DMG captures

| Channel Rack | Drum Rack |
|---|---|
| ![Rack](docs/rc35/rack-dmg.png) | ![Drums](docs/rc35/drums-dmg.png) |
| **Piano Roll** | **Playlist** |
| ![Piano](docs/rc35/piano-dmg.png) | ![Playlist](docs/rc35/playlist-dmg.png) |
