# Pocket DAW RC1 · Stability checks

This build uses Alpha 45.0 song storage. Keep the original ROM and save together. Use a copy of the battery save for testing. Do not load emulator save states across builds.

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
