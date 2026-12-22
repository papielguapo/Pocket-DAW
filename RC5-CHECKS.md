# Pocket DAW RC5 · Editing during playback

## Try it

1. Keep the original ROM and battery save together. For emulators that pair files by name, copy your save as `Pocket-DAW-RC5.sav` alongside `Pocket-DAW-RC5.gb`. Boot the ROM normally. Emulator save states are specific to a build.
2. Load a song with a PCM bass. In **Channel Rack**, open **Bass → Instrument**, highlight the fourth row and start playback. Alternate **A** to open **Bass FX** and **B** to return. Check the beat and the highlighted row. Try adjusting **Drive**, **Reverse**, **Sample Start** and **Gate**.
3. In **Instrument → Rename**, pick a name or choose **Custom**. Use **Left/Right** to move and **Up/Down** to change a character. **A** applies the label, **B** steps back and **Auto** restores the automatic name. Save the song to keep changes. Labels can contain up to eight characters.
4. For a drum, use **Drums → Instrument → Rename** to choose a row, or open **Edit Tools → Rename** from the row. Try editing while a noise hat plays. Check that the name survives playback and that **B** returns to the picker or tool you came from.
5. In Studio, open the matching RC5 ROM before rendering a song. Use a new destination folder for the mix and four stems.

## Navigation benchmark

The same 150 BPM song and button sequence ran in binjgb for 1,440 frames per case. The table shows the largest gap in emulated video frames between observed changes of the playback step. A sixteenth note at this tempo takes about six frames. Smaller gaps are better. This test measures sequencer timing, with one observation per frame. Speaker latency and individual audio clicks require separate listening tests.

| Action | GBC RC4 | GBC RC5 | DMG RC4 | DMG RC5 |
|---|---:|---:|---:|---:|
| Play without navigating | 7 | 7 | 7 | 7 |
| Open and close Bass FX | 23 | 8 | 40 | 11 |
| Browse bass sounds | 11 | 8 | 16 | 10 |
| Browse drum sounds | 12 | 8 | 15 | 9 |
| Browse pulse sounds | 11 | 8 | 15 | 9 |
| Move in Drum Rack | 9 | 7 | 13 | 8 |
| Move in Piano Roll | 9 | 8 | 12 | 9 |
| Move in Playlist | 8 | 8 | 11 | 8 |
| Move in Mixer | 8 | 8 | 11 | 8 |

During the short Bass FX test, four step positions went unobserved on RC4 GBC and two on RC4 DMG. The RC4 DMG test also reached the rack and piano unexpectedly. RC5 stayed in Instrument and Bass FX, with zero skipped positions on either model.

In the longer RC5 test, each model completed 390 open/close cycles over 18,720 emulated frames. Both recorded 3,134 step changes and zero skips. The worst gaps were 9 frames on GBC and 11 on DMG. Some timing variation remains under load. A separate five-minute Studio Playlist run per model passed playback, marker, and project-integrity checks.

## Save and display checks

- The 512 KiB ROM retains the 128 KiB battery save layout and version 9 mixer data. Test songs went from RC4 to RC5 and back on both models. Each fresh boot checked 1,024 note and length bytes and started playback.
- An interrupted write with a partial slot signature prompts for overwrite on retry. This protects the slot from a silent overwrite. It cannot reconstruct missing bytes.
- The tests check custom names during noise playback, return paths, and submixer order after saving and loading.
- The PCM display tests compare all 1,728 waveform tile bytes to a reference for bass and drums, both at default settings and with drive, reverse, start offset and a 50% gate.
- Studio exported a stereo mix and four aligned, non-silent 44.1 kHz stems. Summing the stems gave a relative RMS error of about 0.42% against the mix.

## Reproduce from a built checkout

Run these commands in PowerShell with the project test save available. Repeat the two model-specific checks with `dmg` in place of `cgb`.

```powershell
python tests/release.py
$env:POCKET_NAV_CYCLES = '13'
node tests/emulate.cjs cgb navAudio bassFxOpen
Remove-Item Env:POCKET_NAV_CYCLES
node tests/emulate.cjs cgb playlistTiming 5
```

Physical consoles, cartridge power loss, external MIDI clock and mobile audio buffering still need hands-on validation.
