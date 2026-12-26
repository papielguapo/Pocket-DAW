## Workflow 13E · Playback review

Playback now gets more time while the Channel Rack is being restored. Choose **Settings → Sound Edit** to switch between LIVE, AUTO and SOLO. In an isolated editor, START toggles the preview and B returns to the previous playback state.

- Reduced timing variation during Rack returns and sped up the four lane previews.
- Kept 20 song slots, 16 patterns and the existing 128 KiB save layout.
- [Measurements and limitations](docs/Workflow13E.md)

## 1.1 RC 3 · Engineer mode

- Hide the guide and follow Pocket Worm during playback in Channel Rack, Drums, Piano Roll, Playlist and Windows.
- Preview conditional steps in Transform and choose Paint Track, Paint Active or Paint All in Playlist.
- Open the sample library directly from Add Drum.

## 1.1 RC 2 · First Beat

- Compare your own rhythm with the lesson using SELECT. Your notes stay intact.
- Try the 1 MiB ROM and three original demo tracks in the [browser player](https://papielguapo.github.io/Pocket-DAW/v1/). Download a backup after saving in Songs.
- Studio for Windows adds F4 help and Ctrl+F for the first empty song slot. F1, F2 and F3 keep their original functions.

The ROM and demo SAV in the ZIP have matching names. Extract them into a new folder. Never overwrite your working save. Studio is a separate download.

131 emulator checks and five Studio suites passed. Peak button-to-video-memory response was 66.49 ms on DMG and 33.04 ms on GBC. Physical hardware and mobile device testing remain pending.

# Pocket DAW Simple

## Alpha 45.0 · Quick Edit and save protection

Idle undo copies check the target slot before each chunk. If all history slots are busy, retries stop until the next edit. The latest undo remains available. The fullLive emulator test fills the ten candidate areas with full and partial signatures, compares their bytes after painting, and checks undo. The maxForm case exercises 64 bars. Both are part of the 336-case release run.

## Alpha 14.0 · Quick Edit

Hold **SELECT** on a PU1 or PU2 note in Piano Roll. **Note Sound** sets that note, **Paint Sound** sets the brush for new notes and **Used Sounds** picks a sound from the pattern. In Playlist, hold **SELECT** and press **B** for **Song Form**. Time estimates one pass at the internal tempo, including repeats. Live Piano Roll edits stage undo data in small chunks while idle. The save format stays unchanged.

## Alpha 13.7.1 · Settings → About

New cartridge artwork and scrolling credits with Pocket Worm. Open **Settings**, press **↑** from the first row and choose **About**. **A** or **B** returns to the same row. **START** controls playback without leaving the credits.


## Alpha 13.7

- Restore melodic labels and colors after pulse drums or bass. Show MULTI for mixed families and MIX in compact views.
- Browse sounds used in a pattern and paint new notes with a selected instrument on each pulse.
- Expand stereo traces with A. Freeze the view independently of playback and return with B.
- Retain the v9 save format and optional PUL1 instruments.

## Alpha 13.6

- Choose Speech in Bass and sequence 36 original synthesized units in Piano Roll. Keep the six rows of sounds separate from the unit selector and envelope.
- Move SMP out of the engine selector while retaining playback for existing songs. Use Drum Rack for WAV hits.
- Assign pulse presets per note. The optional PUL1 save extension keeps the v9 project layout and uses automatic instruments if its checksum fails.
- Color pulse notes by instrument role in the rack and Piano Roll.

## Alpha 13.3

- Reduce work inside the PCM interrupt for pitched samples, reversed audio, simultaneous voices and full ducking. Keep the oscillator trace resident during playback and update the mixer and oscillator faders in place.
- Keep the 16-bit onset clock for native slides. Separate slide state from piano zoom and remember the resolved waveform for rolls, modulation and drum handoffs. Monitor the quantized sample or pattern sound during A and MIDI recording.
- Validate a song before writing, invalidate the destination before its first payload change and check SRAM readback before publishing the slot. Keep edits dirty on failure. Preserve the v9 layout, optional sample locks, 17 songs and three templates.
- Validate Studio exports, protect interrupted slots, recover compatible legacy FL template titles and display the extended ROM's bass labels.

## Alpha 13.2

- Choose a PCM slot per note in SMP MELO, paint with a fixed sample and identify sounds by color and number.
- Preserve sample locks in undo, duplication, song transfers, templates and the Studio renderer. Keep the 17 song slots and three user templates.
- Keep DRAW WAVE within the graphics buffer. Reuse scratch space for the mixer, presets and Pocket Worm.
- Add five optional maps with automatic progression at 11 fruit each, side doors, No Walls, local Top 5 tables with 12-character names and a move-count tiebreaker. Keep the original Classic best and exclude automatic play.

## Alpha 13.1

- Save independent pulse and bass preset choices per pattern in PAT SOUND.
- Play pulse percussion and bass patches, slice PCM into 4, 8 or 12 cuts and add vinyl or wind to NOISE.
- Show instrument roles in the rack and Playlist. Refresh the manual and gallery.


## Alpha 9 · Workflow & Polish

- Added Instrument page jumps, direct sound access, contextual shortcut guides and a unified command panel.
- Added per-note slide and roll controls on sustained notes and direct drum pitch, velocity and pan lanes.
- Added linked full-bar append in Playlist, including repeats and section names. Occupied hidden bars are protected.
- Added Produce FX comparison, native pitch/duty modulation, pattern volume and drum pan LFO writes, point curves, and PCM controls.
- Expanded undo and redo with temporary snapshots in unused high slots. Fixed track routing and dirty flags after saving.
- Retained the 512 KiB ROM and 128 KiB save format.

## Alpha 8

Arp pitch bars, playback cursor, ghost note toggle, independent clip duplication, three automation curves, native synth presets and song-wide slide rate. Studio preserves extended project data and uses the Alpha 8 renderer map.

- Named save browser, direct Noise snare and hat shortcuts, Fill 2/4 previews, separate group favorites and a timed beat test for DMG and CGB.

- Pattern Bars previews the chain. Select cycles Half Time by pattern for Key + Pluck, Bass and Drums, alone or combined.
- The 808 Slide lane estimates sample duration. Fill and Alternate Pan show a preview before applying edits.
- Song Setup opens for new songs and templates. Key, scale, chromatic override, swing and BPM are separate from confirmed pitch transforms.
- Empty is the factory template. Three independent custom template records coexist with all 17 songs. Songs includes the new 16-bar Bongologie beat.
- The rack grid and note editors support step-by-step horizontal navigation. The ROM and desktop sample selectors share ten groups.
- Studio now has separate Samples, Songs and Templates, and MIDI / LSDj views. Pocket Worm has directional eyes and a global shortcut.

- Amen Cuts and Choppa Dark, two original 16-bar songs. New lane grid, pan faders, beat LEDs and continuous command bars for DMG and CGB.

- Added graphical drum lanes, per-hit chance or roll contours, protected fills, alternating pan, humanization, melodic ghost notes, targeted PCM bass slides and scene performance controls. Expanded ROM to 512 KiB with unchanged SRAM size. Updated mobile and Windows ROM readers.

- Empty projects start with Kick and + Add. Added per-song drum ordering, repeatable sample families and a hold-to-roll step editor with pitch, velocity and a large waveform.

- Added a seventh toolbar tab for a full-screen scope, four channel meters, source selection and display hold. Updated the grey transport bar, vertical faders, switches and scroll handles.
- New default branch with a fixed waveform, four scrolling controls, per-strip position recall and direct access to volume automation. Hold A on a mixer channel to open it.
- Session controls for 808 ducking and crossfade. Existing v9 songs remain compatible.

## Changes · 2.0.0-alpha.7

- Alpha 1 · Scale highlighting, blocked rows and directional navigation.
- Alpha 2 · Preview and transpose tonal notes and pitched 808 hits across eight patterns. Cancel and undo supported.
- Alpha 3 · Scale adaptation by degree, Wave conflict menu, Make Unique, Playlist cues and DJ launch grid, memory view, automatic Pocket Worm, .pdaw project transfer and MIDI tools.

- Alpha 4 · Five editable cover templates, LSDj conversion in Windows Studio and an [installable mobile player](https://papielguapo.github.io/Pocket-DAW/).

- Alpha 5 · Paint across pattern boundaries in both directions. PAT displays the active pattern.

- Alpha 6 · Dedicated Bass browser and design controls, combined sample and Noise rack, per-hit tuning, triplets, PCM crossfade, native wave restart, cross-channel range and drum rack copy, paste preview, updated mixer and mobile guide. The save format remains v9.

- Alpha 7 · Added Gassed Up (plugg) and Shine N Peace (jerk) to New Project and Templates, including 16-bar arrangements and individual .pdaw files. Tested both full loops and the custom tempo option.

The public 0.3 release remains available. Back up saves before migration. Project tools require a v9 save. A hardware test with real link partners is still required.
