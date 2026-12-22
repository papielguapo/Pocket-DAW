# Pocket DAW RC2 · Stability checks

This build uses Alpha 45.0 song storage. Keep the original ROM and save together. Use a copy of the battery save for testing. Do not load emulator save states across builds.

## Changes since RC1

The Piano Roll now shows HOLD SEL:QUICK EDIT on a melodic note. Hold A still opens the note editor. Quick Edit describes how to tune drum hits, edit a sound, select notes and repeat melodic notes or drum hits.

On DMG, a low-priority sample hat is rejected before the wave channel can interrupt an active snare or clap. The hatReject test forces the DMG priority path in both emulator configurations.

The editor stages up to 320 bytes per idle pass. If a new edit arrives early, it can reuse the completed portion of the mixer and lane backup after checking that the destination bank is still free. The undo project is reused only after a complete copy.

## Live input benchmark

Eight A presses during playback with a right tap between notes, 33 frames between successive attacks. Values count frames from button press to the note write. Audio output latency depends on the system and was not measured.

| Model | RC1 frames | RC2 frames | Mean RC1 / RC2 |
|---|---|---|---|
| CGB | 3 5 5 5 5 5 5 5 | 3 3 3 3 3 4 3 3 | 4.75 / 3.125 |
| DMG | 5 12 20 12 20 12 20 14 | 5 12 20 11 18 11 20 13 | 14.375 / 13.75 |

Both runs checked all eight undos and redos. DMG still has a 20-frame worst case. The spaced livePaintPulse scenario remains at 3 frames on CGB and 4.25 on DMG.

## Save interchange

Run `node tests/emulate.cjs cgb compatWrite` with the source build, then `node tests/emulate.cjs cgb compatRead` with the other build. Set POCKET_TEST_ROM and POCKET_TEST_NOI to the matching ROM and symbols for each invocation. Repeat with dmg. The test writes a temporary 128 KiB fixture under build, compares 1,024 note and length bytes after booting the second build and checks playback. Both directions passed between Alpha 45.0 and RC2. This does not certify every preset and project combination.

## Find an edit

| Where | Gesture | Result |
|---|---|---|
| Piano Roll, empty step | Hold SELECT | Zoom, roll brush and tools |
| Piano Roll, existing note | Hold SELECT | Length, velocity, slide speed, roll and pitch |
| PU1 or PU2 note | Hold SELECT, then choose Note Sound | Change one note |
| PU1 or PU2 note | Hold SELECT, then choose Paint Sound | Set the instrument for future notes |
| Drum Rack, existing hit | Hold SELECT | Roll, velocity, pan, pitch and access to Drum Piano |
| Quick Edit | Tap SELECT | Show the shortcut list |
| Shortcut list opened from Quick Edit | B | Return to the same selection |
| Quick Edit | B | Return to the grid |

During playback, zoom changes take effect after stopping. The undo copy runs in chunks only while the Piano Roll is idle and the link is off. With no spare history slot, the latest undo remains available.

## Physical validation sheet

Run on each console separately. Record the model, cart, firmware, power source, ROM checksum and headphones or recorder used. Use a disposable save and a second backup.

1. Start a new song. Set 150 BPM. Write eight short PU1 notes while playing. Listen for late attacks. Compare with playback stopped. Record button and audio together to measure actual onset.
2. Loop PCM bass with a noise snare. Add sampled hats. Change pitch, pan and gate for five minutes. Listen for abrupt cuts on empty or muted events. A real sample trigger can still replace another voice.
3. Keep playback running for 30 minutes. Switch between Piano Roll, Playlist, Mixer and Quick Edit. Record audible dropouts and the exact keys used.
4. Stop playback. Save to a free slot, reload and verify notes, pan and velocities. Repeat ten times. After the final save completes, power cycle and verify the first and last songs.
5. Back up the test save and reload a duplicate under Alpha 45.0. Compare names, pattern lengths, note edits and arrangement. Keep the original backup untouched.

| Model | Input to sound | PCM cuts | Playback | Save cycles | Cold boot | Result |
|---|---|---|---|---|---|---|
| DMG | | | | | | Pending |
| CGB | | | | | | Pending |
