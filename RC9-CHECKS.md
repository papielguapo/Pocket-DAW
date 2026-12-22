# Pocket DAW RC9 · Display and playback

RC9 separates the original Game Boy's gray header and footer from its white editor while PCM playback and controller input continue. The LCD interrupt now runs directly from fixed ROM. The DMG timer allows only the LCD and VBlank interrupts to run during sample work. Input polling stays in fixed ROM, including when a sample bank is selected. CGB keeps its normal timer mask.

## Checks on the release cartridge

- **171 of 171** focused emulator checks passed. These include the PCM decoder, polyphonic mix, fast live input, MIDI, navigation during playback, undo and Pocket Worm. The four Windows Studio test groups also passed.
- Run `node tests/emulate.cjs dmg dmgBands` to check 33 settled PU1, PU2 and 808 envelope states at 150 BPM. All 528 frames kept their original background shades and stable tiles. The same test detected changes across 334 frames in RC8.
- Longer stress runs at 123, 199 and 240 BPM tested 4,224 frames each. There was a brief white footer on one frame at 123 BPM and two at 199 BPM. None appeared at 240 BPM. These intermittent delays remain under investigation.
- During the eight-note Piano Roll test, live note writes took at most two frames on both models. Each run checked eight undos and eight redos. This measures note registration, not speaker latency.
- The 17-song local test save loaded and played on both models. After live edits and pattern copying, all 17 stored records matched the original in four readback comparisons. Keep a backup before saving changes. All slots in this test set are occupied.

The release uses the existing 128 KiB v9 save format and the original sample layout. Measurements are from binjgb emulation. Physical consoles, flash cartridges and analog output have not been tested here.
