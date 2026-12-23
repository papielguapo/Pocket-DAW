# Pocket DAW 1.1 | Quick Edit RC

[Website](https://papielguapo.github.io/Pocket-DAW/v1/) · [Try Quick Edit RC](https://github.com/papielguapo/Pocket-DAW/releases/tag/v1.1.0-rc.1) · [Stable 1.0 + three demos](https://github.com/papielguapo/Pocket-DAW/releases/download/v1.0.0/Pocket-DAW.zip) · [Player's manual](MANUAL.md)

## Your first beat

On Home, press **Right** for eight short lessons. In a project, press **SELECT**, highlight **More / Shortcuts** and press **Down** to see your pattern. Pick **Settings → Guide → Beginner** for short explanations of the selected controls.

| First Beat | Drum Piano | Bass FX |
|---|---|---|
| ![Kick pattern](previews/guide/beatKick.png) | ![Quick Edit](previews/guide/quickDrum.png) | ![Gate help](previews/guide/helpGate.png) |

Hold **SELECT** on a step for Quick Edit. Drum Rack and Drum Piano use the same order for Roll, Velocity, Pan and Pitch. Quick Edit shows P01 through P16. Tap **SELECT** again for shortcuts or **B** to return.

**Before testing** back up your SAV. The RC ships without a save file. Use a copy of your own save with the same base name as the ROM. Twenty slots share compressed storage. Tested in emulation on DMG and GBC. Physical cartridge testing is pending.

![Playlist](launch/demo0.png)

## RC43 · Mix all 16 patterns

Open **Playlist** while stopped. Press **SELECT + START** together to play the full arrangement. Tap **A** to pause in **ALL CLIPS**. Select a track and bar with the D-pad and hold **A + ← / →** to choose any of the 16 patterns or a rest. **START** plays from that bar. **B** returns to the local playlist.

| Playlist | ALL CLIPS | Continuous play |
| --- | --- | --- |
| ![Open ALL](docs/rc43/launch39.png) | ![Edit any source](docs/rc43/grid40.png) | ![Playback across banks](docs/rc43/cross39.png) |

[Complete controls](MANUAL.md#continuous-playlist) · [Saving](MANUAL.md#saving) · [RC40–43 results](RC43.md)

- The local editor still groups notes in two banks of eight. Each part holds up to 16 positions with its own repeats. ALL follows both parts in order. Pinned clips can use either bank in any position.
- **START** alone in the local editor keeps normal playback and live editing. ALL requires internal clock, Link off and no queued launch or live effect.
- **Studio RC41 and later** can move, extract and import complete compressed projects as **.pd16**. Keep the matching ROM with your battery save. Legacy .pdaw and conversion tools are for eight-pattern projects.
- The 20 slots share a compressed pool. Keep backups. Earlier ROMs cannot play the new pinned assignments.

## Beat to song

| Song Form | Build Song | Review |
|---|---|---|
| ![Open Build Song](docs/rc37/form-cgb.png) | ![Arrange four parts](docs/rc37/plan-cgb.png) | ![Confirm the arrangement](docs/rc37/review-cgb.png) |

1. Stop playback. In **Playlist**, hold **SELECT** and tap **B** for **Song Form**. Release SELECT and tap it again for **Build Song**.
2. Choose **BAR** to keep the current bar's mix of clips or a pattern in the active bank for a single pattern. An empty bar defaults to the current pattern. Select 8, 12 or 16 bars. The top line estimates the duration of the new section.
3. Choose **APPEND** to keep earlier bars or **REPLACE** to rebuild the active playlist. Check the mode before applying. A one-bar project defaults to Replace.
4. Move down to **Intro, Verse, Hook or Outro**. Left/right picks a track and **A** toggles it. Columns 1 and 2 are the pulses, B is bass and D is drums. A dash means no notes are available. For a quick build, press up from Source to jump to **Apply to Song**.
5. Press **A** to review and **A** again to confirm, or **B** to cancel. Press **START** in Playlist to listen. **Song Form → Undo** reverses the arrangement as one edit.

Clips stay linked. Editing a pattern changes every clip that uses it. The limit is 16 playlist positions. If hidden bars block the operation, extend the song and inspect those bars first. Hold **SELECT** and press **↑/↓** in Playlist to jump between section starts.

| Intro | Hook | Capacity warning |
|---|---|---|
| ![Intro](docs/rc37/intro-cgb.png) | ![Hook](docs/rc37/hook-cgb.png) | ![No room to append](docs/rc37/blocked-cgb.png) |

[Performance and DMG screenshots](RC37-CHECKS.md)

## RC36 · Slides and phrase editing

| Slide to step 04 | No destination in this pattern |
|---|---|
| ![Slide and target](docs/rc36/slide-cgb.png) | ![No later pitched note](docs/rc36/missing-cgb.png) |
| **Four-step selection** | **Preview at steps 09–12** |
| ![Range and length](docs/rc36/range-cgb.png) | ![Transposed preview](docs/rc36/ghost-cgb.png) |

**Slide.** On PU1, PU2 or Bass, press SELECT + A over the source note. The footer shows the next pitched step, for example `ON>04`. The triangle marks the destination note. `ON>--` means there is no later pitched note in the active range. Playback rules are unchanged.

**Phrase.** Press B + SELECT and choose Select. Extend the range in either direction. LEN includes both ends. Press ↑ to preview a duplicate or ↓ to move. During preview, ←/→ moves one step and SELECT + ←/→ jumps by the selection length, stopping at the pattern edges. ↑/↓ transposes. A commits and B cancels. For example, a four-step phrase at 05–08 jumps to 09–12 with SELECT + →.

[RC36 checks and DMG screenshots](RC36-CHECKS.md)

## RC35 · Composing on the grid

| Channel Rack | Drum Rack |
|---|---|
| ![Step 05 in the second beat](docs/rc35/rack-cgb.png) | ![Selected drum step in the left margin](docs/rc35/drums-cgb.png) |
| **Piano Roll** | **Playlist** |
| ![Slide and note editing](docs/rc35/piano-cgb.png) | ![Pattern brush and clip editing](docs/rc35/playlist-cgb.png) |

- **Channel Rack** — Press Right to enter the grid. The orange beat number on GBC follows your editing cursor. The moving playback marker follows the music.
- **Drum Rack** — The two digits at the left of the ruler show the selected step from 01 to 16. Hold A for step effects. Hold SELECT for Quick Edit.
- **Piano Roll** — Hold A on a melodic note or its sustained part to edit it. SELECT + A toggles slide. SELECT + B changes the roll. Hold SELECT for Quick Edit.
- **Playlist** — The number after PUT is the pattern you will paint. Tap A to place it or hold A to open clip options.

[RC35 checks and DMG screenshots](RC35-CHECKS.md)

## RC34 · Envelope refresh

On Game Boy Color the ADSR plot now starts refreshing after four idle input passes. DMG keeps its RC33 schedule. The release suite checks that the Attack curve changes and returns to the original shape after the value is restored. Controls and v9 songs remain compatible.

[RC34 measurements and limitations](RC34-CHECKS.md)

## RC33 · Playback while editing

Each sequencer step resolves its pattern assignments after queued scene changes. The mixer skips redundant gain and humanization calculations while preserving the random sequence. Meter decay uses a single pass over all 13 channels.

[RC33 measurements and limitations](RC33-CHECKS.md)

## RC32 · Envelope response

During playback, the ADSR slider updates immediately and the plot follows after a short idle period tuned separately for DMG and GBC. On DMG with internal timing, the full envelope redraw starts in the first quarter of a step to leave time before the next note. Controls and save format are unchanged.

[RC32 test report](RC32-CHECKS.md)

## RC31 · Live editing and memory

- Oscillator and envelope plots yield to edits during playback. History preparation avoids pending input and unfinished graph uploads.
- Redo reuses the startup cache after launch. This recovers 1,399 bytes of work RAM while keeping the v9 save format and all 20 song slots.
- See [RC31 checks](RC31-CHECKS.md) for emulator measurements and remaining hardware tests.

## RC30 · Save a variation

- **Songs → Save As** offers the first free slot. A saves immediately and makes the copy your active song. B cancels.
- **Open Song → highlight a song → SELECT** opens **Use as Template**. A loads the saved arrangement into Song Setup and selects a free destination. Save Song writes the new version when ready. Save current edits first if you need to keep them. B cancels before loading.
- In the song list, SELECT replaces the previous jump to the current slot. A still opens the original. If all slots are occupied, both copy actions show **No Free Slot** and block the operation. Incomplete save signatures also count as occupied.
- The About screen has a new cream worm in color and a monochrome version on DMG. A or B returns to Settings.

**Undo with a full cartridge.** One undo and one redo have dedicated space even with 20 songs saved. Additional history uses spare space only while the corresponding song slots are unused. Open or create a song to start a fresh history. Back up your SAV before upgrading. The old personal templates now occupy slots 18–20.

## RC28 · Shared controls

The mixer, sound browser, instrument rack and sound editors share control artwork. The vertical grip identifies the visible part of a list. A dark notch shows the center of the fader. Toggle position remains visible in monochrome. No shortcut, sample or project format has changed.

Developers can reuse the primitives in `src/ui_parts.h`. The artwork in `src/ui_art.h` occupies the original 18 tile IDs, 236–253. It is included once by bank 11. Use the existing panel loader before drawing a full fader or rail. Views that own only the first five tiles must not use end caps or the scrollbar. Keep the 16-step control scale and the CGB attribute pass separate. The 2bpp art is shared by DMG and CGB. No additional frame task or allocation is required.

For art-only releases, run `python tests/check_ui_only.py path/to/RC27.gb` after building. The test rejects changes outside the shared atlas and global checksum. See RC28-CHECKS.md for capacity and validation.

## RC27 · Playback and visual polish

No new instruments or commands. Production uses a common status bar and a fixed guide. In Performance Pads the cursor marks your selection, ON marks what is playing and Q marks the queued pad. In Groove Designer the lower strip identifies the offbeats affected by swing. Advanced Tables shows the level and pan of each step. A dash means the channel pan is inherited. Sample Slicer matches the source waveform to the sample label. Orange marks the active slice. KEY is its piano key and KEYS is the mapped range.

Run `python tests/edit_clock.py --jobs 2 > clock.log` and `python tests/check_latency.py clock.log` for the controller-to-VRAM timing check. These timings exclude display scanout and host audio buffering.

## RC26 · Production tools

From Channel Rack hold SELECT, tap B and release both buttons to open CREATE. Tap SELECT twice to reach PRODUCTION. Choose with Up/Down and press A. B returns one level. START toggles playback.

* **Performance Pads** — Move across the eight patterns with the D-pad. SELECT switches between patterns and song scenes. A starts the selection when stopped. During playback A queues a change at the next boundary. Tap A on the queued pad again to cancel.
* **Groove Designer** — Up/Down selects a voice or drum lane. SELECT switches between delay and swing. Left/Right changes the offset in 1/32 of a step. Delay applies to every hit. Swing adds delay to alternating hits. A clears both values on this lane. Only positive offsets are supported.
* **Advanced Tables** — Use MOD TABLE for steps 01–04. In ADV TABLES select PU1, PU2 or native WAV with SELECT. Use Up/Down to pick a field and Left/Right to edit steps 05–08. Each step combines shape, pan, level and a pitch offset of 0, 3, 7 or 12 semitones. The extension follows the voice across the song. Disable it for the original four-step sequence.
* **Sample Slicer** — Choose one WAV drum lane with Up/Down and divide its sample into 4, 8 or 16 equal slices with Left/Right. Stop playback to audition. SELECT cycles through cuts. A applies the configuration. In that lane's Piano Roll key 25 triggers the first slice, 26 the second and so on. The mapping repeats. Select OFF and press A to clear it. This shares the hardware WAV channel with bass.

### Save compatibility

The RC30 Studio build supports legacy v9 files only. Keep a backup of your .sav before trying another version. The v9 song layout and 20 song slots are retained. The new settings use a separate 32-byte record per slot. Missing or invalid records fall back to neutral settings. Older editors may drop these settings. The ROM has 64 banks and still uses 128 KiB battery-backed cartridge RAM.

## RC15 · Editing during playback

**Get to the creative tools.** From Channel Rack, hold SELECT and tap B. Tap SELECT in CREATE to jump to Drum Kits, Instruments, Riff Machine, Wave Synth and Mod Table. Tap SELECT again for PRODUCTION, then once more to return to the top. Inside Wave Synth, SELECT still changes tabs.

| Creative tools | Restored Bass settings | Editing during playback |
|---|---|---|
| ![CREATE page](previews/guide/fastCreate.png) | ![Cutoff recall](previews/guide/recipe15.png) | ![Filter](previews/guide/liveFilter.png) |

**Hear an edit.** Enable Settings → Auto Preview. With playback stopped and Link off, Left/Right plays a short WAV audition of the edited shape. The END control auditions the target, FRAME auditions that position and STEPS auditions each target. Rate and mode give a static reference. Apply and hold a long note to hear the moving result. B leaves an unconfirmed edit without changing the song.

**Keep the knobs.** Apply twice with A, then press A again for My Sounds. Select one of the three Bass slots and save the named instrument. LOAD it and return to Wave Synth to recover the controls. The optional RC15 settings record is checked against the rendered waveform. Older patches keep their original audio data. Their original controls cannot be recovered. Back up the full battery save, as these extra settings live outside individual song records. CURRENT always refers to the current custom waveform.

During playback the applied patch stays active. Numeric oscillator, filter and drive edits update the control first, then refresh the trace when the gesture ends. Stop before replacing the Bass instrument.

## RC14 · Wave Synth Pro

From Channel Rack, hold SELECT and tap B. In CREATE press Up twice and open WAVE SYNTH. This instrument always edits the native Bass WAV voice. Save your current patch first if you need it later.

**First sound.** Tap SELECT three times to reach MRP. Choose END, press Right to change the destination, then set MODE to PING PONG. Watch the purple trace move. Choose FRAME and use Left/Right to hold one of the 16 positions. Switch tabs to resume. Stop transport and press A twice to replace the current Bass wave and hear a note. Press A again for MY SOUNDS.

| OSC | FIL | DRV |
|---|---|---|
| ![Oscillator](previews/guide/prowave.png) | ![Resonant filtering](previews/guide/wpFilter.png) | ![Wave folding](previews/guide/wpDrive.png) |

| MRP | MOD | My Sounds |
|---|---|---|
| ![Sixteen frames](previews/guide/wpMorph.png) | ![Four motion targets](previews/guide/wpMod.png) | ![Save a named bass patch](previews/guide/wpSave.png) |

Use Up/Down to select a parameter and Left/Right to edit. SELECT cycles through the five tabs. START toggles transport. B exits. Before confirmation, changes affect only the preview. The upper orange marker shows the morph frame. The lower bar shows the selected numeric control.

* **OSC** mixes one of 20 source waves with a second 20-wave oscillator. Blend ranges from 0 to 16. Phase shifts the second wave by 0–31 samples. Octave selects unison, +1 or +2.
* **FIL** offers low-pass, high-pass and band-pass with 16 cutoff and resonance positions. These are relative to the waveform cycle. The filter settles over three cycles before rendering a fourth.
* **DRV** offers clipping, folding, saturation and bitcrushing. Amount controls the first three. Bits controls the crusher from 1 to 4 bits. Filter and drive shape the start wave during editing.
* **MRP** interpolates 16 positions from OSC, a factory source or CURRENT (the project's custom wave) to one of 11 target waves. OFF disables morphing. Editing OSC, FIL or DRV returns START to OSC. Use LOOP, PING PONG, ONE SHOT or REVERSE with five rates. Each note restarts the motion. Long notes make slow settings easier to hear.
* **MOD** selects linear movement, an LFO, ENV IN, ENV OUT or four editable frame targets. Changing any STEP selects STEPS. Step targets share the Bass motion table's four level/pan fields. Save a separate preset before replacing those fields. ENV IN and ENV OUT shape the morph position. The volume ADSR remains in Sound Designer.

**Save and reuse.** After applying, press A to open MY SOUNDS. On SAVE AS, select one of three Bass slots with Left/Right, press A, edit the name and press A to save. LOAD recalls the rendered 32-sample wave, motion and instrument settings. For patches made before RC15 the original oscillator, filter and drive values are baked into the start wave. Reopening Wave Synth without a matching RC15 preset starts a fresh edit. Pick CURRENT in MRP to reuse the saved start wave. Pattern and note locks can override the selected sound.

The animated editor preview runs while stopped on MRP and MOD. Its speed is illustrative. Audio uses the note clock and updates Wave RAM between notes or during a held note when the frame changes. PCM playback retains priority. The ROM keeps the v9 save layout. Use RC14 for songs with new motion settings. Earlier ROMs do not implement these modes.

For the optional two-minute transport check, set `POCKET_MORPH_SOAK=1` and run `node tests/emulate.cjs dmg producer13 cycle`. Repeat with `cgb`.

## RC13 · Producer tools

From Channel Rack, hold SELECT and tap B to open CREATE. Press Up to reach the new tools at the end of the list. Stop playback before applying a wave, generating a riff or loading a kit. Confirm those operations with A twice.

### Change a sound on PU1, PU2 or Bass

Open Instrument, highlight Change Sound or Bass Sound, and press Right. In ONE SOUND, use Left/Right for the bank and Up/Down for the range. THIS PATTERN shows the selected pattern number. ALL 8 PATTERNS includes unused patterns on that channel. Check the note count. SELECT previews while stopped. A reviews, A again applies and B cancels. The edit clears sound locks in the selected range and keeps the notes and effects.

| One pattern | Entire channel |
|---|---|
| ![Pattern scope](previews/guide/oneSound.png) | ![Full scope](previews/guide/oneReview.png) |

| Instruments | Wave Synth | Riff Machine |
|---|---|---|
| ![Instrument grid](previews/guide/probrowse.png) | ![Wave preview](previews/guide/prowave.png) | ![Riff generator](previews/guide/proriff.png) |

* **Instruments** — Move in two columns with the D-pad. Down from Kicks or Snares opens page 2. The orange scrollbar tracks all eight rows. A jumps to the first sound in the category. Choose VOICE to cycle Harmony, Melody and Bass. The first nine shortcuts use pulses, defaulting to Harmony if Bass is selected. Bass WAV, 808 PCM, Samples and Noise open their respective banks. Hold A in the browser to mark a favorite. MY SOUNDS opens your saved patches.
* **Wave Synth** — See [Wave Synth Pro](#rc14--wave-synth-pro) for the current editor.
* **Riff Machine** — Choose a rhythm with Up/Down and one of four variations with Left/Right. BROKEN skips beats, SPARSE leaves space, STRAIGHT plays steady eighths, OFFBEAT plays between them, PAIRS groups notes and SYNCOPATED shifts accents. BOOM BAP, DEMBOW and DNB BREAK offer three additional grooves. These nine choices generate 36 rhythm and pitch combinations. Applying replaces the selected melodic pattern in the project scale. START plays the result.
* **Mod Table** — Select a native voice. Edit four steps of level, pan, pitch and tone. ROTATE VOL/PAN shifts level and pan together while keeping pitch and tone in place. Save the instrument in MY SOUNDS for reuse.
* **Drum Kits** — Pick one of ten slots and switch between SAVE and LOAD with Left/Right. Kits take the song name. Loading changes the drum setup, including row order, names, mute states, levels and sample references. It preserves painted steps. Keep the same ROM sample bank to hear the same sounds.

| Kits | Table | Beat Templates |
|---|---|---|
| ![Kit storage](previews/guide/prokit.png) | ![Table](previews/guide/protable.png) | ![Factory beats](previews/guide/genres2.png) |

![Voice and favorites](previews/guide/provoice.png)

### Start with a beat

Open Templates. Choose Plug, Drill, Hard Techno or Favela Funk for a pre-painted P01 rhythm using the noise channel. Empty starts without hits. Left/Right selects the delete action. Confirm twice with A. Removed factory entries remain available for restoration, including Empty. These switches are saved separately from all song slots.

| Plug | Drill | Hard Techno | Favela Funk |
|---|---|---|---|
| ![Plug](previews/guide/style1.png) | ![Drill](previews/guide/style2.png) | ![Hard Techno](previews/guide/style3.png) | ![Favela Funk](previews/guide/style4.png) |

## RC12 · Live playback and sound editing

[RC12 test report](RC12-CHECKS.md) · [Piano Roll](#draw-a-phrase) · [Sound Designer](#save-and-compare-instruments) · [Pocket Worm](#pocket-worm) · [Studio](#pocket-daw-studio-for-windows)

### Sound editing during playback

Try this on an empty song. Choose **Harmony**, **Melody** or **Bass**, open **Sound Browser**, choose an instrument with **A** and tap **START** twice. The oscillator keeps the same 144 × 48 trace when you play and stop. During a quick run of adjustments, the fader and numeric value move first. The waveform catches up when you release the control.

| OSC stopped | OSC playing |
| --- | --- |
| ![Native WAV at rest](previews/guide/scopeIdle4.png) | ![Same waveform during playback](previews/guide/scopePlaying4.png) |

### Shape a sound without leaving the song

In **Channel Rack**, choose **Harmony**, **Melody** or **Bass**. Hold **SELECT** first and tap **B** to open **Create**. Use **← →** to choose a pattern, then open **Sound Lab**. The orange segment follows the envelope stage you select on Color. Use **↑ ↓** to pick a control, **← →** to change it, **A** to audition while stopped and **START** to listen in context.

| Harmony | Melody | Bass |
| --- | --- | --- |
| ![Harmony curve](previews/guide/labCurve0.png) | ![Melody curve](previews/guide/labCurve1.png) | ![Bass curve](previews/guide/labCurve2.png) |

**Vol LFO** writes a repeating volume shape to the selected pattern. **Macro** links decay and release with pulse duty or bass drive across the channel. The two faders recognise matching settings when you reopen the panel. A custom shape can show 00. Opening the panel preserves it. Adjusting **Vol LFO** replaces the lane.

During playback, painting a note in the Piano Roll adds it to the grid. It sounds when the playhead reaches that step. To hear a note straight away, stop the transport first.

### Consistent command cards

In **Drum Rack**, hold **SELECT** on a pad, then choose **Row Options** in Quick Edit to open **Drum Channel**. The three bottom lines show how to move a row, choose an action and go back. The footer stays together in both display modes.

| Drum Channel in Color | Drum Channel on DMG |
| --- | --- |
| ![Drum channel controls](previews/guide/rowMenu.png) | ![Drum channel controls on DMG](previews/guide/rowMenu-dmg.png) |

### Name a synthesized sound

* **Noise drums** — In Drum Rack, hold **SELECT** on a **NOI** row and choose **Rename** in Quick Edit. You can do this on an empty step or a hit. It names the whole row. Switching to WAV hides the command and keeps the label.
* **PU1, PU2 and native WAV bass** — In Channel Rack highlight the channel name, press **A** and choose **Rename** in **Instrument** just above **Edit Tools**. This changes the channel label across patterns, including notes with a different preset. Bass routed to PU1 uses the Bass label.
* **PCM samples and Speech** — These engines omit the command. Previous song labels survive loading and saving.

Use **↑ ↓** to change a character and **← →** to move among eight positions. **SELECT** cycles through suggested names and a blank entry. **A** accepts the label, a blank name restores automatic naming and **B** cancels. **START** controls playback. Save the song to keep the change.

| Noise in Quick Edit | Synth in Instrument |
| --- | --- |
| ![Noise row actions](previews/guide/rowQuick.png) | ![Instrument actions](previews/guide/synthNameEntry.png) |

| Drum row | Whole channel |
| --- | --- |
| ![Naming a Noise drum](previews/guide/nameNoise.png) | ![Naming PU1](previews/guide/nameSynth.png) |

Tap **SELECT** for Windows. With Channel Rack highlighted, press **↑** for the tempo strip.

### Draw a phrase

In the **Piano Roll**, hold **B** first, tap **SELECT**, then release both. In **Edit Tools** tap **SELECT** again for **Note Brush**. In the drum piano, pressing SELECT first and then B opens the lanes instead. **↑ ↓** chooses a row and **← →** changes it. **A** returns to the piano. **B** returns to Tools. Your choices apply to newly drawn notes. Each melodic channel keeps its own settings during the session. Drum rows share one brush.

| Note Brush | Ghost before paste |
| --- | --- |
| ![Velocity ramp from 6 to 15](previews/guide/motionBrush.png) | ![Dashed notes at the proposed destination](previews/guide/pasteGhost.png) |

| Setting | What to listen for |
| --- | --- |
| **Slide** | On PU1, PU2 or Bass, start a bend toward the next note. Draw the destination too. A final slide without a destination uses the engine's octave fallback. The oscillator or sample must support bends. |
| **Repeat** | X1 plays once. X2, X3 and X4 retrigger within each step. |
| **Roll Level** | RISE or FALL changes the level on each retrigger. Choosing a contour from X1 starts a triplet. Native WAV has three nonzero hardware levels. |
| **Pitch Walk** | Hold **A** and move horizontally. Each new cell goes up or down one pitch. Melodies follow the active scale lock. Choose FLAT to stay on one pitch. |
| **Velocity** | RAMP interpolates between FROM at step 01 and TO at step 16. Swap the levels for a decrescendo. KEEP preserves the step level. |
| **Humanize** | Randomize velocity by up to 0–5 units, bounded within 1–15. Timing stays on the grid. |
| **Reset Brush** | Press **A** on this row to reset these settings. Existing notes stay intact. |

**Try a rising hat fill.** Open a hi-hat in its drum piano. Choose **Repeat X3**, **Roll Level RISE**, **Pitch Walk FALL** and **Humanize 02**. Press **A** to return, then hold **A** and move right across four empty steps.

**Preview a copy.** In Edit Tools choose **Select + Copy**, extend the range with **← →** and press **↑** to duplicate or **↓** to move. The dashed outlines show visible pitches and lengths at the proposed position. Move them with **← →** or jump one phrase with **SELECT + ←/→**, transpose with **↑ ↓**, then press **A** to paste or **B** to cancel. **SELECT + A** repeats a copy. The GHOST header shows the destination steps.

### Save and compare instruments

In **Channel Rack** choose PU1, PU2 or Bass. Open **Instrument → OSC / ADSR** (Wave / ADSR on native Bass). Hold **SELECT** and tap **↓** for **My Sounds**. Each channel has three persistent slots in the cartridge save, shared by its songs.

| PU1 | PU2 | Bass |
| --- | --- | --- |
| ![Pulse 1 patch](previews/guide/customPatch0.png) | ![Pulse 2 patch](previews/guide/customPatch1.png) | ![Bass patch](previews/guide/customPatch2.png) |

- **Save As** picks a slot with **← →**. Press **A**, choose up to eight characters with **↑ ↓** and move with **← →**. **A** writes the slot and **B** cancels. Back up the entire SAV to keep the presets with the projects.
- **Load** changes the channel default while retaining pattern and note overrides. **Load All** asks for a second **A** before clearing sound assignments across all patterns. The previous instrument is available for comparison.
- **Set A** captures the current sound. Return to OSC, adjust it and reopen My Sounds. Tap **SELECT** to swap between the two settings. While stopped you hear a preview. During playback the next trigger uses the new setting unless a sound assignment takes priority.
- **Scope** sets NOTE, PATTERN or CHANNEL for **Volume**, **Roll X**, **Slide** and **Pitch**. Check PAT and STEP at the bottom, set a value and press **A** on that row. The edit targets existing note starts. Pitch transposes up to 12 semitones in either direction and skips out-of-range results. Channel covers all eight patterns.
- **Seq** applies a four-step volume and pan shape to a pulse or native WAV instrument. Choose **Fall**, **Rise**, **Orbit** or **Bounce**. The instrument, ADSR and motion sequence are shared by the channel. The song stays in v9 format.

Use the bundled RC12 Studio when replacing samples. It supports both the earlier and current waveform preview layouts. Keep each ROM with its matching sample bank.


## RC10.2 · Pocket Worm and shared sounds

[Windows Studio guide](#pocket-daw-studio-for-windows) · [RC10.2 test report](RC10.2-CHECKS.md) · [RC10.1 test report](RC10.1-CHECKS.md) · [RC10 test report](RC10-CHECKS.md) · [RC9 display checks](RC9-CHECKS.md) · [RC8 editing checks](RC8-CHECKS.md)

**Play [Pocket Worm](#pocket-worm)** with your own music. Enter **↑ ↑ ↓ ↓ ← → ← →**, pause with **A** and press **→** to try Lines. Five challenge boards now generate new walls on selection and retry. The fruit cycles through the four Channel Rack colors.

### Use one instrument across a song

In **Channel Rack**, choose **PU1**, **PU2** or **Bass**. Press **←** for **Sound Browser**, highlight a sound, then tap **A**. When the channel has individual assignments, **Apply Sound** asks what to do with them. Use **↑ / ↓** to choose, **A** to apply or **B** to return to the same sound. To go straight to **For All**, hold **A** and tap **↓** promptly. Holding A alone toggles a favorite.

| Sound Browser | Apply Sound |
| --- | --- |
| ![Sine highlighted with the For All shortcut](previews/guide/browserAll.png) | ![For All highlighted on Bass](previews/guide/browserForAll.png) |

- **Keep Locks** changes the default sound and keeps the individual sounds assigned to patterns and notes. If every note has its own sound, the new default may be inaudible.
- **For All** gives all eight patterns on the selected channel one shared instrument. This includes patterns outside the Playlist. It clears that channel’s pattern and note sound assignments and turns off its sound brush. The Designer opens so you can adjust the shared instrument. For example, switch a mixed Bass lane to **Sine** and edit its envelope once. Pitches, lengths, velocities, pan, rolls, slides and automation stay in the score. Different notes can still sound different because of those settings.
- When there are no separate sounds to keep, **A** goes straight to the Designer. The shortcut still opens the confirmation. Drums keep their individual rows. If Bass is using PU1, switch it to the native WAV or 808 engine before changing PU1 independently.

### Use one sound on just one pattern

From the same channel, press **A** for **Instrument**, then **↑** and **A** on **One Sound**. You can also highlight **Change Sound** or **Bass Sound** and press **→**. The first suggestion follows the sound at the cursor. Choose **Channel** to follow the current channel settings, or select a specific preset to keep a separate pattern sound.

| Choose a preset and scope | Check before applying |
| --- | --- |
| ![Reese for one Bass pattern](previews/guide/oneSound.png) | ![Review of the affected notes, with two command rows](previews/guide/oneReview.png) |

**← / →** changes the sound. **↑ / ↓** switches between **This Pattern** and **All 8 Patterns**. Tap **SELECT** while stopped to audition. **START** plays or stops the existing arrangement. Press **A** to review and **A** again to replace the sound assignments. **B** goes back one screen. Applying a named preset here pins that preset to the chosen patterns. Use **For All** in the browser when you want every note to follow later channel edits.

**One undo step** means the entire replacement can be undone at once. From Channel Rack, hold **SELECT** and press **←** to undo or **→** to redo. Later edits to the sound have their own history. Sound brushes are temporary editor choices.

The Channel Rack and Bass FX panels draw their grids in shorter passes. The scope and stereo XY monitor give the sequencer time to advance during a view change. On the original Game Boy, the editor keeps the light center and gray control strips in sync with the LCD during PCM playback. No new setting is needed.

Open a melodic channel's Sound Designer, start playback and use **SELECT** to switch between **OSC** and **ENV**. Pick Attack, Decay, Sustain or Release with **↑ / ↓**. Tap **← / →** to change the value. The number updates first. The curve catches up as you finish turning the control.

While playing, quick adjustments to the same ADSR control form one undo step. Change rows or pause for a little over half a second to start a new one. To undo from the rack, hold **SELECT** until the shortcuts appear, then press **←** for Undo or **→** for Redo. The available history depth depends on unused save slots. Existing v9 songs still load without conversion.

To try an existing set, keep matching filenames such as `Pocket-DAW-RC12.gb` and `Pocket-DAW-RC12.sav` together. Open the cartridge and choose **Open Song**. Back up the save before testing overwrites. If your emulator keeps battery saves separately, import the SAV there.

Studio includes the RC12 factory ROM. Use **F1** for samples, **F2** for saves and **F3** for conversions.

## Alpha 45.0 · Quick Edit and save protection

Hold **SELECT** on a PU1 or PU2 note for Quick Edit. The help row distinguishes changes to one note, a brush for future notes and reuse of a pattern sound. Zoom changes made during playback apply when stopped.

![One note](previews/guide/instrumentQuick0.png) ![Brush](previews/guide/instrumentQuick1.png) ![Used sounds](previews/guide/instrumentQuick2.png)

## Alpha 14.0 · Quick Edit

Hold **SELECT** on a PU1 or PU2 note in Piano Roll. **Note Sound** sets that note, **Paint Sound** sets the brush for new notes and **Used Sounds** picks a sound from the pattern. In Playlist, hold **SELECT** and press **B** for **Song Form**. Time estimates one pass at the internal tempo, including repeats.

![Quick Edit](previews/guide/quickNote0.png) ![Song Form](docs/rc37/form-cgb.png)

## Alpha 13.7.1 · Settings → About

New cartridge artwork and scrolling credits with Pocket Worm. Open **Settings**, press **↑** from the first row and choose **About**. **A** or **B** returns to the same row. **START** controls playback without leaving the credits.

![Title](previews/guide/emulated-start.png) ![Settings](previews/guide/aboutMenu.png) ![Credits](previews/guide/about.png)


[Visual shortcut index](docs/Shortcuts.md)

**A four-channel beat maker for Game Boy and Game Boy Color.** Write melodies, chop drums, draw bass slides and perform up to 64 bars from 16 playlist positions. The same ROM runs in monochrome and color.

[**Player’s manual**](MANUAL.md) · [Earlier public ROM](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/simple/mobile/pocket-daw.gb) · [Mobile player](https://papielguapo.github.io/Pocket-DAW/) · [Español](ES.md) · [Screen reference](#screen-reference) · [Playback tests](PLAYBACK.md) · [Changelog](CHANGELOG.md)

## Alpha 13.7 · Multiple instruments on one pulse

| Channel Rack | Used sounds | Playlist | Mixer |
|---|---|---|---|
| ![Mixed pattern](previews/guide/pulseRack0.png) | ![Instrument list](previews/guide/used0.png) | ![Mix label](previews/guide/multiPlaylist0.png) | ![Mix strip](previews/guide/multiMixer0.png) |

Hold **A** on a PU1 or PU2 note. From **Length**, press **↑** once for **Sound**, twice for **Paint**, or three times for **Used**.

| Control | Left / right | A |
|---|---|---|
| Sound | Assign a preset to this note. AUTO follows the pattern, then the channel. | Audition while stopped. |
| Paint | Choose OFF or a preset for new notes on this pulse. | Copy the current note's preset or switch the brush off. |
| Used | Browse distinct sounds in order of first use. | Copy the displayed preset to the brush. CHANNEL follows the default. |

Try a kick on step 1, a pluck on step 3 and a bass on step 5. The Rack shows **MULTI** when families differ. The Playlist and Mixer shorten it to **MIX**. Multiple presets from one family retain the family name. Each pulse still plays one note at a time. Orange marks percussion, purple bass, green PU1 melodies and blue PU2 melodies. **P** marks the active brush on an empty step and **I** identifies a preset assigned to a note. Loading a project resets the brush and keeps the note assignments.

### Stereo scope zoom

| Meters | Full stereo | Full stereo on DMG |
|---|---|---|
| ![Meters](previews/guide/stereo.png) | ![Expanded L and R](previews/guide/scopeFull.png) | ![DMG](previews/guide/scopeFull-dmg.png) |

Open **Select → Monitor**. Switch views with **↑ ↓**. Press **A** in either compact view to expand it. During playback press **A** again to freeze or resume the picture. **← →** chooses MIX, PU1, PU2, WAV or NOI. **B** restores the meters. **Start** controls playback. SIM indicates a modeled trace.

## Alpha 13.6 · Speech and pulse instruments

| Speech | Voice notes | Pulse sound | Note colors |
|---|---|---|---|
| ![Speech bank](previews/guide/voiceKeys.png) | ![Voice piano](previews/guide/voiceRoll.png) | ![Sound picker](previews/guide/pulseNote0.png) | ![Pulse notes](previews/guide/pulseColors0.png) |

Open **Bass → Wave / ADSR**. Press **↑** from the first control, then **← →** to choose **PCM, WAV, SPEECH or PU1**. From PCM, two taps right select Speech. Press **↓**, browse with **← →** and audition with **A**. In Piano Roll each key triggers a synthesized sound. Write a phrase one note at a time. Speech shares WAV with PCM drums. Use Noise drums to avoid cutting off a syllable.

On PU1 or PU2 hold **A** on a note and go **↑** from Length to **Sound**. Choose with **← →** and audition with **A** while stopped. **AUTO** restores the pattern or channel sound. On Game Boy Color, bass is purple and percussion orange. Save with the matching Studio version to preserve per-note instruments.

## Alpha 13.5 · Modulation table

In the pulse or native bass editor, tap **Select** three times from OSC. In **SEQ**, move down to **TABLE A** and press **A**. Each column represents one step. Adjust level, pan, duty or wave shape and pitch from the same view. Press **Select** to audition while stopped, **Start** for transport and **B** to return to the same step. [Try the stereo chord exercise](MANUAL.md#modulation-table).

| PU1 | Native bass | DMG |
|---|---|---|
| ![Pulse table](previews/guide/modGrid0.png) | ![Wave table](previews/guide/modGrid2.png) | ![DMG table](previews/guide/modGrid1-dmg.png) |

## Alpha 13.4 · Playing cuts

In numbered SMP modes, Piano Roll shows the cut and keeps all 12 keys available with scale guidance on. Pitched samples now resolve odd sample offsets. Full aligned blocks at native rate and unity gain skip redundant processing. [Try the sampler exercise](MANUAL.md#sampler).

## Alpha 13.3 · Editing while playing

Play a song, select a pulse in Channel Rack and press **←**. Adjust **DUTY** or move down to **LEVEL**. During playback the waveform refreshes at full detail after a series of quick adjustments. A quick series of adjustments on the same live control counts as one undo gesture.

- **Record** with A or MIDI. Monitoring follows the sound assigned to the destination step, including PAINT LOCK and PAT SOUND.
- **Listen** to a sustained note under a drum hit. A native WAV patch can resume after the drum borrows its channel. Repeats use the sound that started the note. Slides on PU1, PU2 and native bass keep their timing during long sessions. Playing bass leaves piano zoom alone.
- **Save** into a spare slot when a take matters. The ROM checks the project and reads back the written blocks before marking a song complete. If you see **ERROR**, keep the console on and retry in a different slot. A failed overwrite can leave its destination incomplete.
- **Transfer** with the matching Studio build. Studio verifies a new copy before moving it into place, flags interrupted slots and offers to export pending changes when you close the editor. Keep the matching ROM alongside the SAV for custom samples.

[Playback measurements and limitations](PLAYBACK.md) · [Live oscillator on Color](previews/guide/oscLive.png) · [Live oscillator on DMG](previews/guide/oscLive-dmg.png)

## Alpha 13.2 · Sample locks and Pocket Worm

Older SMP songs still play. See [legacy sample controls](MANUAL.md#sampler).

[Play five optional Pocket Worm maps and save a local Top 5](#pocket-worm). This revision also fixes a DRAW WAVE overrun that could overwrite notes.

## Alpha 13.1 · Pulse drums and Sampler

**Source build.** Build this revision with [the Windows instructions](#build-from-source) for the controls below. The mobile download may be an earlier build. [Browse the screenshot gallery](Gallery.md).

| Channel Rack | Playlist | Pulse browser |
|---|---|---|
| ![Kick and snare](previews/guide/pulseDrums.png) | ![KIK and SNR](previews/guide/pulsePlaylist.png) | ![Pulse percussion](previews/guide/pulseKit0.png) |

### Give a verse and a hook different instruments

Select the pattern **before** opening Sound Browser. From Harmony, Melody or Bass, tap **Select → Sound Browser**. Hold **A** and tap **→** promptly to open **PAT SOUND**. The header shows the pattern being edited. **↑ ↓** selects a sound, **← →** jumps five rows, **A** assigns it, and **B** cancels. Choose **GLOBAL** to follow the channel again. The dot marks the saved choice.

| P01 · verse | P02 · hook | P02 · separate pulse parts |
|---|---|---|
| ![808](previews/guide/pat808.png) | ![Reese](previews/guide/patReese.png) | ![Rack](previews/guide/patBand.png) |

Try **Bass P01 → 808 01**, then **Bass P02 → REESE**. Put P01 and P02 next to each other on the Bass Playlist row. Choose different pulse patches on the two melodic tracks. Press Start in Song mode. The sequencer uses each track’s own clip, including when several clips point to the same pattern. Changing that pattern affects every use of it.

The saved choice overrides the instrument at note onset. Mixer, effects and channel edits remain shared. **Reese** is a single Game Boy wavetable with a rough, harmonically rich shape. It does not duplicate two detuned synths. Switch away from the dedicated PU1 bass engine before assigning independent PU1 or Bass sounds. Drum sample banks remain shared.

### Turn either pulse into a drum or bass

1. Highlight Harmony (PU1) or Melody (PU2). Tap **Select** and choose **Sound Browser**. Check the pulse number above the waveform.
2. Use **↑ ↓**. From the first sound, **↑** wraps to the last. **A** loads the highlighted sound and opens its editor. **B** backs out. Hold **A** to mark a favorite.
3. Edit **Duty** and **Level** on OSC. Tap **Select** for ENV and adjust attack, decay, sustain and release with **← →**. Press **A** while stopped to audition. The drum pitch contour is built into the patch. Its timing is independent of ADSR.
4. Return to Channel Rack and paint the part in that channel's Piano Roll. Start at C4 for drums or C2–C3 for bass. C2 is the lowest native pulse note. A pulse can play one note at a time. Choosing a patch changes the sound of that channel's existing notes.

| Browser | Rack | Playlist and Pattern Bars | Sound |
|---|---|---|---|
| Kick Deep / Hard | KICK | KIK | Falling pitch with a low tail or shorter attack |
| Snare Tap / Zap | SNARE | SNR | Fast, uneven pitch changes for a tonal snare |
| Bass / Bass Sub / Bite / Pluck | BASS | BAS | Classic, sustained square, narrow pulse or short pluck |

![Pulse bass choices](previews/guide/bassPair0.png) ![Two pulse basses](previews/guide/pulseBassRack.png)

The green and cyan track colors still identify PU1 and PU2. Neither patch takes WAV or NOISE. To layer a hiss under the snare, add a NOISE hit on the same step. The dedicated Bass track's **ENG PU1** option instead borrows PU1 and locks Harmony.

### Vinyl and wind on NOISE

| Vinyl crackle | Wind | Dry noise |
|---|---|---|
| ![Crackle](previews/guide/vinylNoise.png) | ![Wind](previews/guide/windNoise.png) | ![Off](previews/guide/airOff.png) |

Open **Drums**, choose a NOISE row and open **Engine/Edit**. On **AIR** use **← →** to select **Vinyl Crackle**, **Wind** or **Off**. Press **A** to test. Crackle changes the noise clock irregularly. Wind moves it in a repeating sweep. Both start in 15-bit mode. Adjust pitch, texture, width and decay after choosing a preset. Off stops the modulation and keeps the current tone controls. The effect belongs to that row. Another noise hit interrupts it.

### Arrange and mix

- **Channel Rack → Select+B → Strum**. Select cycles through ascending and descending strokes spaced one, two or three steps apart. Confirm with A twice.
- **Playlist → Select+←** appends the section from the cursor to the next marker or song end. The four tracks reference the same patterns. Use Undo to reverse the append.
- **Mixer → Master → A** opens Monitor. B returns to the mixer. During playback, live faders update immediately and the detailed waveform refreshes when playback stops. Rapid adjustments to the same control share an undo step.
- **Studio → FLP export** includes Playlist.csv as an arrangement reference. FLP import reads Pattern 1 and tempo. Verify the result in FL Studio before relying on it.

| Strum | Append a section | Master monitor |
|---|---|---|
| ![Strum](previews/guide/strum126.png) | ![Section](previews/guide/part126.png) | ![Monitor](previews/guide/master126.png) |

## Quick Edit

In the Piano Roll or on a Drum Rack row, **hold SELECT** for Quick Edit. Choose with ↑ ↓, press **A** to open the highlighted action and **B** to return. Press **SELECT** again to read all shortcuts. A short tap from the editor still opens Windows.

| Cursor | Available actions |
| --- | --- |
| Melodic note or sustain | Length, duplicate, velocity, slide, speed, roll, pitch, zoom and tools. B restores the original step after a slide edit. Slide speed is shared. |
| Empty melodic step | Zoom, roll brush and tools. Zoom switches between 8 and 16 steps while stopped. |
| Drum hit | Rename (NOI only), roll, velocity, pan, pitch, drum piano, Drum Lab, row options and tools. |
| Empty pad | Rename (NOI only), drum piano, Drum Lab, row options, fill every two steps and tools. |
| Drum piano | Zoom and velocity/pan lanes. On a hit, edit pitch, roll, velocity and pan directly. |

| Empty pad | Active drum hit | Quick Edit on DMG |
| --- | --- | --- |
| ![Quick editing an empty pad](previews/guide/quickPad.png) | ![Quick editing pan](previews/guide/quickKit.png) | ![Monochrome Quick Edit](previews/guide/quickKit-dmg.png) |

## Workflow & Polish

[Download Alpha 9](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.9/Pocket-DAW-Alpha-9.gb) · [Starter song library](Pocket-DAW-Playlist.sav) · [Editing guide](docs/Workflow.md)

Back up your existing save before switching versions. For a fresh library, give the ROM and the starter SAV the same base name. Loading the starter save replaces the songs in that save file.

![Channel Rack actions, bass slide, pulse triplet, drum pan, volume curve and linked bars](previews/guide/alpha9.png)

### Try a beat

1. Choose **New Song → Empty**, check the key and tempo, and press **A**. On a channel name, **Left** edits the sound. **Right** enters the steps.
2. On **Drums**, press **A** then **Right** to add a sound. Press **B** to leave the browser. Hold **A** on a hit and choose **Roll ×**. Pick 3 for a triplet. On **Pitch**, **Velocity** or **Pan**, press **A** to open its lane.
3. In the **Piano Roll**, hold **A** anywhere on a sustained note. Pick **Slide** and press **A** to toggle it, or use **Roll ×** to repeat the note. **B** returns to the step you held.
4. Open **Playlist** with Select. Hold **Select** and tap **Right** to append a linked copy of the current column with all four tracks, the section and the repeat count. **Select + A** still makes an independent copy of a single clip. **B+UP:SHOW** means a hidden bar occupies the destination.
5. Open **Songs → Save Song**. To undo or redo edits from a rack, Piano Roll or Playlist, hold **Select** until the guide appears, then press **Left** or **Right**.

### Sound and automation

| Instrument row | Press Right |
|---|---|
| Piano Roll / Drum Rack | Browse sounds or add a drum |
| OSC / ADSR, Wave / ADSR, Engine/Edit or Drum Engine | Open LFO routing |
| Beat FX, Drum FX or Bass FX | Compare effects in Produce FX. Select switches between processed and original playback. A commits, B cancels. |
| Automation | Pin and join points on the volume curve. Select chooses the curve. |

**Left** jumps between pages in Instrument. Hold **Select** for the current editor's shortcuts. [See the controls and limitations](docs/Workflow.md).

## Studio and earlier features

[Download the previous Alpha 8 bundle with Windows Studio](https://github.com/papielguapo/Pocket-DAW/releases/tag/v2.0.0-alpha.8). Back up your save first. Use the bundled SAV only for a fresh library. Keep the ROM and save under the same base name.

![Arp Table, Ghost Notes, Playlist, Automation, Sound Lab and Slide](previews/guide/alpha8.png)

| Window | Try this |
|---|---|
| Arp Table | Each bar shows pitch relative to the root in semitones. With C as the root, +00, +03, +07 and +12 play C, E-flat, G and the next C. A tests the sound. A + Start loops it. |
| Settings | Toggle Ghost Notes with A to hide or show other parts in the Piano Roll. |
| Playlist | Press Select + A on a clip to make an independent copy in the next free position on that track. Keep a pattern slot free. |
| Automation | Select + A cycles linear, ease-in and ease-out. Hold A and press Up or Down to draw a ramp from the cursor to the end of the pattern. |
| Sound Lab | From OSC press Select + Up. On Preset choose Plugg, Trap or Chip with Left/Right and apply with A. Use a native synth voice. The moving marker over OSC/MOD indicates playback position. |
| Instrument → Slide | Select + Left/Right changes the song-wide glide rate between normal, fast and slow. The slide itself is set per note. |

Studio reads older projects and preserves drum labels, pulse slides and glide speed in extended project files. Use this version of Studio for the Alpha 8 ROM. WAV rendering requires Node.js.

## Playlist & Mixer

**B + Start** opens the clip under the cursor. **A** paints the pattern shown beside PUT. Hold **A** for clip options. Empty cells show the length shortcut.

In Mixer, tap **A** on a channel to cycle controls. The header shows the selected value. Use **Up/Down** to change it or open Submix and FX. Hold **A** to edit the channel.

![clipSource](previews/guide/clipSource.png) ![clipBlank](previews/guide/clipBlank.png) ![panReadout](previews/guide/panReadout.png) ![muteReadout](previews/guide/muteReadout.png) ![soloReadout](previews/guide/soloReadout.png)

## Quick Rack

On a channel name, **A** opens the instrument menu and **Select + A** opens Piano Roll or Drums. On the step grid those actions swap. Opening a sustained note from the grid keeps the selected step and shows the sounding pitch.

From Kick, hold **B** and tap **Down** to jump to **+ ADD** when there is room. Press **A** to choose WAV or Noise, or **B** to return to Kick.

![Channel](previews/guide/rackQuick0.png) ![Grid](previews/guide/rackGrid0.png) ![Kick](previews/guide/quickKick.png) ![Add](previews/guide/quickAdd.png)

## Loop & Arp Table

In Slide and individual note lanes such as Velocity and Pan, press **A** to loop the current pattern from rest. In Arp Table, channel Velocity and Automation, hold **A** and tap **Start**. Stop with **Start** or leave with **B** to restore the previous playback mode. Batch actions still use A to apply.

Each green column in Arp Table is one step. The numbers are semitones above the root. With C as the root, +00, +03, +07 and +12 play C, E-flat, G and the next C. Press A to audition the sound alone.

![Slide](previews/guide/hearSlide.png) ![ARP](previews/guide/arpEditor0.png) ![Pocket Worm](previews/guide/wormCream.png)

## Piano Roll

Open **Instrument → Slide** just below Velocity on PU1, PU2, native Bass or 808. Move left/right along the pattern. Up or down toggles slide on the selected note, including when you are over its sustain. The bottom line shows the destination. Press B to return to Slide in the instrument menu.

![Instrument](previews/guide/instrumentSlide2.png) ![Slide](previews/guide/slideFromMenu2.png)

On an empty step, **Select + B** sets the roll brush for new notes. Over a note it changes just that note. **X3** means a triplet. Hold **A** to edit, then tap **Select** for Velocity and again for Slide. **B** returns one level at a time and keeps the keyboard still while the selected pitch is visible.

![X3](previews/guide/rollBrushEmpty.png) ![Roll](previews/guide/rollPaint.png) ![Controls](previews/guide/quickNote0.png)

## Sound Lab and melodic slides

Open **OSC** on Harmony, Melody or Bass and press **Select + Up**. Choose **Capture A**, change the sound, then use **Swap A/B** to compare. Audition with playback stopped. The comparison buffer is temporary and clears on song load. Save the version you want to keep.

- **Clock** locks motion to sixteenths, eighths or quarter notes during playback. Free uses the patch rate.
- **Evolve** applies a four-step duty sequence on pulses or switches native WAV shapes (original, sine, triangle, square). Use left/right for variations. **Reverse** swaps steps 2 and 4. PCM supports comparison and audition.
- **Select + A** on a Piano Roll note toggles slide. The next note in the pattern gets a triangle at its right edge. A native slide takes about 63 ms and rises an octave if there is no target. Keep the original SAV when exporting with older Studio builds.

Hold **Select** in Sound Lab to see commands for the current engine. Press **B** to close help, then **B** again to return to the original OSC row.

![Sound Lab](previews/guide/soundLab.png) ![WAV](previews/guide/labHelp2.png) ![PCM](previews/guide/labHelp2PCM.png) ![PU1](previews/guide/nativeSlide0.png) ![PU2](previews/guide/nativeSlide1.png) ![Bass WAV](previews/guide/nativeSlide2.png)

## Reading the controls

![Direction labels in Settings shortcuts](previews/guide/moreSettings.png)

**Hold Select alone** for about two thirds of a second to see the current editor’s shortcuts. If Quick Edit opens, tap Select again for the full list. Use ↑ ↓ for more pages and B to return to the same control. Playback continues. For combinations, press the second button before the help opens. In the channel rack, piano roll, drum rack and playlist, **←** undoes the last edit from this help screen and **→** redoes it when offered. Either returns to the editor.

**B retraces your route.** Open Playlist from Windows and B returns to Windows with Playlist highlighted. Open Change Sound from Instrument, choose a pulse or bass tone with A and tweak it. B returns to the same sound, then to Instrument. A on a drum sample lets you audition the replacement in context and keep browsing. B keeps applied changes. The navigation history stores the last four transitions.

The gray controls stay on screen until you move or change editors. From the rack, piano roll or playlist, **tap Select twice** for **More / Shortcuts**. You can also choose **More** below Settings in the window list. The guide opens on the current editor. Use **← →** to browse 33 topics and **↑ ↓** to flip pages within a topic. **B** returns to the beat. Read the button combination on the left and the action on the right.

| Windows | Drum shortcuts | Guide settings |
|---|---|---|
| ![More](previews/guide/windowsMore.png) | ![Shortcuts](previews/guide/moreDrums.png) | ![Guide](previews/guide/guideBasic.png) |

**Settings → Guide** offers **Beginner** (extra explanations in More), **Standard** (the previous Full layout) and **Expert** (the previous Basic layout with six drum rows). All three keep the same shortcuts. [Learn your first beat](MANUAL.md#first-beat).

| Bass controls | Drum controls | Independent pattern |
|---|---|---|
| ![Bass](previews/guide/helpBass.png) | ![Drums](previews/guide/helpSnare.png) | ![New Copy](previews/guide/pasteNew.png) |

 Back out of Drums with B and reopen it to resume on your last drum row if it still exists. Recalling a favorite while stopped previews it even with Auto Preview off. Press A to load it or B to cancel.

**SEL** means Select, **ST** means Start, **U/D** means Up/Down and **L/R** means Left/Right. Hold the first button before tapping the second. In the piano roll, **Select + B** cycles rolls and **B + Select** opens Edit Tools.

| Channel Rack | Piano Roll | Playlist | OSC / ADSR |
|---|---|---|---|
| ![Rack keys](previews/guide/rackHelp.png) | ![Roll keys](previews/guide/morePiano.png) | ![Playlist keys](previews/guide/helpPlaylist.png) | ![Wave keys](previews/guide/designOsc0.png) |

| Variation controls | Step effects | Sound Lab |
|---|---|---|
| ![Plugg help](previews/guide/createMenu.png) | ![FX help](previews/guide/designFx0.png) | ![Sound help](previews/guide/soundLab.png) |

## From a Plugg Trap beat to a song

Hold **Select first**, then tap **B** in Channel Rack to open **Create**. Use Left/Right to choose the destination pattern. Open Plugg Trap with A, choose one of four variations with Left/Right and a part with Up/Down. Press A twice to replace that part. Your key and BPM stay in place. Start plays the result. Kit settings can affect other patterns.

| Create | Plugg Trap | Sound Lab | Guide |
|---|---|---|---|
| ![Create](previews/guide/createMenu.png) | ![Plugg](previews/guide/pluggLab.png) | ![ADSR](previews/guide/graphAdsr.png) | ![Guide](previews/guide/quickGuide.png) |

Chord Stamp and Strum use both pulse channels. Use Variation, Step FX and Groove to change the rhythm. In **Sound Lab**, use **↑ ↓** to pick Attack, Decay, Sustain, Release, Pitch LFO, Vol LFO or Macro. **← →** changes the value. The selected ADSR segment lights up on the curve. **A** auditions the sound when stopped. **START** plays or stops the song. Vol LFO writes pattern automation. Macro changes decay, release and tone. Use Undo if needed. Pattern automation affects every clip that shares the pattern.

Hold **Select**, then tap **B** in Playlist for **Song Form**. Pick a position, label the section and set Repeat to 1-4. Choose Copy Range and Append Copy to extend the arrangement. Each bank holds eight patterns and 16 playlist positions. Four passes per position give up to 64 bars per bank.

| Sections | Maximum length | Live Set |
|---|---|---|
| ![Sections](docs/rc37/form-cgb.png) | ![64 bars](previews/guide/song64.png) | ![Live](previews/guide/liveSet.png) |

In **Live Set**, press Select to arm capture and Start to play. Choose a pattern with Left/Right, then press A on Queue Pat to switch at the next bar. A on a track toggles mute. Press Select to end capture. Confirm Use Take twice to replace the playlist with up to 16 bars of clip choices. Save the project to keep it.

| EMULATED START | RACK | STRIP |
|---|---|---|
| ![EMULATED START](previews/guide/emulated-start.png) | ![RACK](previews/guide/rack.png) | ![STRIP](previews/guide/strip.png) |

[First beat](#first-beat) · [Navigation](#navigation) · [Song files](#song-files) · [Drums](#drums) · [Note lanes](#note-lanes) · [Piano roll](#piano-roll) · [Sound design](#sound-design) · [Playlist](#playlist) · [Mixer](#mixer) · [Performance](#performance) · [Pocket Worm](#pocket-worm) · [Files and builds](#files-and-builds)

## First beat

1. Press **Start** at the title. Choose **New Song** for a blank 120 BPM loop. In Song Setup, adjust BPM and press A to continue. To hear an existing arrangement, use **Open Song**, select a saved project and confirm Song Setup before pressing **Start**.
2. In **Channel Rack**, move down to **Drums**. Press **→** to focus the grid, then **A**. Place kicks on steps **1** and **9** with A.
3. On **+ Add**, tap **←** for a Noise snare. Paint steps 5 and 13. Return to **+ Add** and tap **→** for a closed Noise hat. A opens the WAV / Noise chooser.
4. Hold **Select** and tap **→** to preview Fill 2 or **←** for Fill 4. Press **A** to apply and **B** to return. Fill skips the kicks and snares already using Noise. With a WAV kick it can add hats on steps 1 and 9 as well.
5. Press **Start** to listen. B returns to the rack. Move up to Bass, press A on the grid and add bass notes. Repeat for Key.
6. Press **Select**, open **Songs**, choose a save slot with ← → and press A on **Save Song**. **Open Song** lists saved names. The example songs live in the starter SAV.

![Quick add](previews/guide/quickAdd.png) ![Fill preview](previews/guide/fastFill.png) ![Saved songs](previews/guide/namedSlots.png)

### From a beat to a song

![Four-bar arrangement](previews/guide/arrangement.png)

Try arranging the same beat four ways in Playlist. Start with keys alone, bring in Bass and Drums, drop the drums for a bar, then bring them back without Bass. Clear a clip with B + A. To change the notes of just one occurrence, use Make Unique first. Save the arrangement in a second slot to keep the original loop.

Run `node tests/emulate.cjs cgb timedBeat arrangeSong` to check clip placement, save, reload and wraparound. Repeat with `dmg` for monochrome.

### Two-minute beat test

The automated test starts at boot with blank save memory. It creates a 120 BPM loop, places two kicks, two snares, four hats, two bass notes and four Key notes, starts and stops playback, then saves. A chord counts as one gesture. Run `node tests/emulate.cjs cgb timedBeat holds` or replace `cgb` with `dmg`. Omit `holds` to test separate taps. The script checks the drum masks, note counts and save status. Timing is simulated and depends on scripted input delays.

| Input | Gestures | Emulated CGB | Emulated DMG |
|---|---:|---:|---:|
| Individual taps | 92 | 53.7 s | 53.7 s |
| Held directions, including four extra seconds of playback | 50 | 39.8 s | 39.8 s |

The longer scripted test adds an 808 slide, copies a clip into a free pattern, changes the copy and saves. It took 83.4 seconds in CGB emulation and 84.5 seconds in DMG emulation. Run `node tests/emulate.cjs cgb timedBeat holds plugRun`. Add `linked` to test shared edits instead.

**Physical hardware is unverified.** Use a backed-up test cartridge with a free save slot. On each model, time three runs from power-on to SAVED, including listening time. Use steps 1 and 9 for Kick, 5 and 13 for Snare, Fill 2 for hats, 3 and 11 for Bass and 3, 7, 11 and 15 for Key. Listen for two complete loops, then save. Power-cycle, reload by name and check all five parts. Record model, cartridge, median time, missed inputs, audio gaps and reload result. The target is under 120 seconds without missing hits.

## Navigation

| WELCOME | TOOL BAR | TEMPO BAR |
|---|---|---|
| ![WELCOME](previews/guide/welcome.png) | ![TOOL BAR](previews/guide/toolBar.png) | ![TEMPO BAR](previews/guide/tempoBar.png) |

**A** opens or applies. **B** backs out. **Start** plays or stops music in the editors. A tap and a hold have different actions. For a chord such as **B + A**, hold B first and tap A. In the footer, **L/R** means left/right, **U/D** means up/down and **SEL** means Select.

| From | Buttons | Result |
|---|---|---|
| Home | ↑ ↓ then A | Continue, New Song, Open Song, Templates or Settings |
| Rack, piano, drums or playlist | Tap Select | Show all eight windows by name |
| Windows | ↑ ↓ or ← → then A | Channel Rack, Sound Browser, Piano Roll, Playlist, Mixer, Songs, Monitor or Settings |
| Windows | ↑ from Channel Rack | Focus tempo, loop/song mode and the active pattern |
| Top controls | A or ↑, then ← → | Cycle fields and change values. ↓ returns to icons |
| Channel Rack | ↑ ↓, then ← → | Pick a channel. Left opens Sound Designer. Right enters step 1. B returns to the channel name. Press B again to return Home. |
| Channel name | A | Open Instrument actions for this channel |
| Channel grid | A | Open the piano roll or drum rack |
| Main editors | B + Select | Open Edit Tools |
| Main editors | Select + Start | Open the Windows list |

| INSTRUMENT | WINDOWS | PATTERN HITS |
|---|---|---|
| ![INSTRUMENT](previews/guide/instrument.png) | ![WINDOWS](previews/guide/windows.png) | ![PATTERN HITS](previews/guide/drumsTagged.png) |

**Instrument** changes with the selected channel. Key and Pluck offer Piano Roll, Change Sound and OSC / ADSR. Bass has Bass Sound and Wave / ADSR. Drums opens Drum Rack, Add Drum or Drum Engine. Further down are Effects, Mixer, Velocity, Slide (melodic channels), Automation, Groove / Scale, Live FX, Edit Tools and Pattern Bars.

**Windows** is a second route to the editors. Move with **↑ ↓**, change the pattern or channel with **← →** where available, then press **A**. **B** from a studio panel returns to this list. **Pattern** shows which of the eight patterns have Key, Pluck, Bass or Kit data. Empty means there are no notes or hits. Pick a row with **↑ ↓** and press **A** to enter the playlist.

## Song files

For RC43, read [Saving](MANUAL.md#saving) before using any external tools. Older Studio instructions below apply to legacy v9 files only.

| SONGS MENU | SONG NAME | CONFIRM SAVE |
|---|---|---|
| ![SONGS MENU](previews/guide/projectMenu.png) | ![SONG NAME](previews/guide/songName.png) | ![CONFIRM SAVE](previews/guide/confirmSave.png) |

| Songs menu | How to use it |
|---|---|
| Slot | Stop playback. Use ← → to choose one of 20 song slots. |
| Save Song | Save into the selected slot. To keep the original, pick another slot first. An occupied slot asks before overwriting. |
| Open Song | Browse 20 numbered saves with ↑ ↓, jump pages with ← → and open with A. Empty slots cannot replace a song. B cancels. |
| Rename | Move around the keyboard. A types, the left-pointing key deletes, + or Start accepts and B cancels. Maximum 11 characters. Save again to store the name. |
| Song Setup | A opens key, scale, guide, swing and pitch tools. ← → sets 40–240 BPM. |
| New Song | Start empty in Song Setup. |
| Templates | Start blank or choose a noise drum pattern. Confirm only if you can discard the current edits. |
| Edit Tools | Undo, redo, copy or move music and name the song. |
| Settings | Preview, profile, startup menu, link mode and memory. |
| Live FX | Momentary effects while the song plays. |
| DJ / Link | Queue a pattern, mute parts, launch a scene or control sync. |

An asterisk in the transport means the project has changes. After saving you may land on the compact song screen. Use **↑ ↓** to pick a field, **← →** to adjust it and **B** to return to the rack.

### Song Setup

| New song | Scale guide enabled | Chromatic editing |
|---|---|---|
| ![New song](previews/guide/newSetup.png) | ![Guide on](previews/guide/guideOn.png) | ![Guide off](previews/guide/guideOff.png) |

**New Song** and **Templates** open this panel after creating the song. For an existing song, go to **Songs > Song Setup**. Use Up/Down to select a row, Left/Right to adjust it, Start to listen and B to finish. Changes take effect as you edit.

- **BPM** sets tempo from 40 to 240. **Swing** adjusts the groove.
- **Key** and **Scale** set the piano roll guide. Neither rewrites existing notes. **Guide** toggles with A. ON dims and blocks pitches outside the scale. OFF allows chromatic entry and retains the key and scale.
- **Free** has no scale lock. When there are pitched notes but no stored scale, **Guess** suggests a major or minor key from the pitch classes across the patterns, giving bass notes extra weight. Turning Guide on from Free uses that suggestion or defaults to minor when there are no notes. Relative keys can be ambiguous.
- **Transpose** moves pitched parts by semitones. **Adapt Scale** changes scale degrees. Select either with A, adjust with Left/Right, preview with Start and confirm with A or cancel with B. To transpose an existing song, open Transpose directly while its original key is still selected.

### Templates

Back up your .sav before updating. RC29 uses the v9 layout. Slots 01–17 stay in place. Former personal templates 1–3 open as editable songs 18–20. Older versions will see those three songs as personal templates.

Open **Templates** and choose **Empty**, **Plug**, **Drill**, **Hard Techno** or **Favela Funk**. The four styles include a programmed noise drum pattern. Use ↑ ↓ to select, then A to open. Save your arrangement in a song slot.

To remove any starter, including Empty, select Delete with ← → and press A twice. B cancels. Select an OFF entry and press A twice to restore it. Studio offers the same switches in Factory Templates. Export a copy of the SAV to keep your changes. The five switches are independent of all 20 songs.

### Songs

| TEMPLATES | AMEN PICK | TECHNO PICK |
|---|---|---|
| ![TEMPLATES](previews/guide/templates.png) | ![AMEN PICK](previews/guide/amenPick.png) | ![TECHNO PICK](previews/guide/technoPick.png) |

[Download the 11-song starter save](Pocket-DAW-Playlist.sav). Keep your own save separate. In Studio, open **F2 Songs → Open SAV**, select a track, use **Move Up / Move Down**, then **Export SAV**. Match the copy’s filename to your ROM. The first 11 slots hold editable tracks and six are free. The ROM contains no built-in songs. Playback between songs is manual.

![Songs on Game Boy Color](previews/guide/mySongs.png)

Choose **Open Song** from Home or **Songs → Open Song** while editing. Only occupied SAV slots appear. **Select** jumps to the current slot. **A** opens Song Setup with the saved tempo, key and scale. Confirm with **A** to enter the Channel Rack in Song mode. With an empty save, **A** starts a new project.

| Empty save | Songs | Song Setup |
|---|---|---|
| ![Empty save](previews/guide/emptySongs.png) | ![Slots](previews/guide/mySongs.png) | ![Setup](previews/guide/savedSetup.png) |

**Amen Cuts** uses PU1 for bass and the current drum kit for the break.

These are editable 16-bar arrangements. Song Setup opens with the original tempo and key settings. Save your changes to a song slot.

| Song | Style | BPM |
|---|---|---:|
| Mask Off | Trap | 150 |
| Dior | Drill | 142 |
| Despacito | Reggaeton | 89 |
| NY State | Boom bap | 84 |
| MTG Coral | Chiptune montagem | 133 |
| Gassed Up | Plugg | 149 |
| Shine N Peace | Jerk | 162 |
| Amen Cuts | Jungle | 174 |
| Choppa Dark | Hard techno | 155 |
| Bongologie | Bongologie | 150 |
| Lavanda RKT | RKT cumbia dark | 96 |

![Lavanda RKT](previews/guide/lavandaPick.png)

**Bongologie** is an original F minor arrangement with syncopated claps, pitched rim hits, pulse stabs and 808 answers.

| Song list | Estimated key | Step 16 | Next pattern |
|---|---|---|---|
| ![Bongologie](previews/guide/bongoPick.png) | ![Guess](previews/guide/keyGuess.png) | ![Last step](previews/guide/rack16.png) | ![Next pattern](previews/guide/rackNext.png) |

Left and Right cross pattern boundaries at steps 1 and 16 in the Channel Rack grid, Drum Rack and piano rolls. A on the Channel Rack grid opens that step in its editor. The piano roll follows linked bars first. Holding A to paint skips the body of sustained notes.

**Amen Cuts** uses syncopated kicks, quiet snare hits and chopped rolls. **Choppa Dark** puts a driven bass between kicks and strips back the arrangement before the drop. Both are original patterns programmed on the four Game Boy channels.

## Drums

### Kick Engine and Noise OSC

**Empty** starts with a Noise kick so you can put an 808 on the same step. In Drum Rack, move to Kick and press Up to open Drum Channels. Press A on **Kick FIXED**, then Left/Right on **Engine** to switch between NOI and WAV. The row stays in place. The engine is shared by all patterns. The original notes, rolls, velocity and pan stay on that row. Check for overlaps after switching. A Noise kick takes priority over other Noise hits on the same step.

On Kick or any Noise row, hold Select, tap B and release both to open **Drum Lab**. Tap Select for the large waveform. You can also hold A on a hit and open the second item. Use Up/Down to choose a parameter, Left/Right to adjust, A to audition while stopped, Start for transport and B to return. The Noise display illustrates the shift register and decay. It reacts to Pitch, Texture, Width and Decay. WAV mode on Kick selects a sample.

| Drum Channels | Kick on Noise | Kick on WAV | Noise design |
|---|---|---|---|
| ![Fixed kick](previews/guide/fixedKick.png) | ![Noise kick](previews/guide/kickNoise.png) | ![WAV kick](previews/guide/kickWav.png) | ![Noise editor](previews/guide/noiseDesign.png) |

### Roll brush and Drum Lab

On a drum row hold **Select** first, then tap **B**. Starting with B instead opens Edit Tools. Choose with ↑ ↓, change with ← →, test the sound with A and use Start to hear the pattern. B returns to the same step.

| Drum Lab | Painted triples |
|---|---|
| ![Drum Lab](previews/guide/drumLab.png) | ![Roll brush](previews/guide/hatPaint.png) |

- **Roll Brush** sets the subdivision for new hits. Choose ×1 for singles, ×2 for doubles, ×3 for triplets or ×4 for four strikes within one step. Tap A or hold A and immediately move horizontally to paint. Both the rack and the drum Piano Roll show 2, 3 or 4 on each subdivided hit. In the Piano Roll, hold Select and tap left or right to adjust the subdivision. The selected number has an inverted background. Hold A without moving to edit one hit.
- **Pitch Drop** lowers successive roll strikes. **Velocity** builds or fades rolls. Explicit hit contours take priority. **Humanize** varies drum intensity slightly. **Hat Swing** delays hats on alternating eighths. These four settings follow the drum pattern each time the song uses it.
- On **Noise** rows, edit pitch, texture, width and decay. These settings follow the instrument across patterns. A previews one strike. Use Start to audition rolls in context. Noise pitch changes in coarse steps.


| EMPTY RACK | PICK KIT | CUSTOM RACK |
|---|---|---|
| ![EMPTY RACK](previews/guide/emptyRack.png) | ![PICK KIT](previews/guide/pickKit.png) | ![CUSTOM RACK](previews/guide/customRack.png) |

| Button | Action |
|---|---|
| ↑ ↓ | Choose a row or + Add |
| ← → | Move through the 16 steps |
| Tap A | Toggle the current hit |
| A + ← → | Paint or erase across the row |
| Hold A | Open Drum Step. On a free step this also creates a hit and selects Roll X. |
| B + A | Open that sound in the drum piano roll |
| B + ↑ ↓ | Move a row with its hits. Kick stays first. |
| B + ← → | Change pattern |
| B + Start | Cycle a sample variant or toggle Noise width |
| ↑ on Kick or Select + ↓ | Manage visible drum rows |
| Select + ↑ on a removable row | Delete Channel. Check the row number, then ↓ and A to confirm. B cancels. |
| B | Return to the rack |

| DRUM MANAGE | STEP ROLL | RESUME |
|---|---|---|
| ![DRUM MANAGE](previews/guide/drumManage.png) | ![STEP ROLL](previews/guide/stepRoll.png) | ![RESUME](previews/guide/resume.png) |

**+ Add → A** lets you choose **WAV Samples** or **Noise Synth** before browsing.

**Select + Down** opens the selected drum row. Choose **Engine/Edit** and use **Left / Right** on Engine to switch between WAV and Noise. A auditions the sound. Changes affect all eight patterns. Hits, pitch, rolls, velocity, pan and the row name move together. Switching needs a free row of the other type, except for Kick. The two engines use different sounds.

**Move Up / Down** reorders the row. Hold **B** and press **Up / Down** for the same action directly in the rack. Kick stays at the top.

| Add | Row options | Quick Edit |
|---|---|---|
| ![Add](previews/guide/addEngine.png) | ![Row](previews/guide/rowMenu.png) | ![Edit the selected hit](previews/guide/quickKit.png) |

**Sound browser.** Use **← →** for the bank, **↑ ↓** for the sound and **A** to add it. You can use different variations from the same family. In **Drum Channels**, A hides or restores a row across patterns, preserving its hits. Kick stays first and cannot be deleted. A opens its engine settings. **Delete Channel** removes the selected row and clears its hits and step settings across all eight patterns. Other rows with the same sound are preserved. You can also hold Select and tap A, then choose Delete Channel at the end of Instrument.

![Delete a drum row](previews/guide/deleteChannel.png)

**Drum Step** contains two kinds of settings. **Change Sound** and **Switch Bank** work on the row or bank. The second item is **Kick Engine** on Kick and **Noise OSC** on Noise rows. **Pitch, Velocity, Roll X, Pan** and **Delete** address the selected step. **Piano Roll** opens its pitched view. **Edit Tools** starts a selection. Use **↑ ↓** to choose, **← →** to adjust and **B** to leave.

**W** rows share WAV with Bass. **N** rows share Noise. The rack holds one fixed Kick, four additional sample rows and four additional Noise rows. Only one Noise voice and one WAV voice are available. An X marks a step occupied by another sound on the same hardware channel. Crosses follow the grid colors, blue-gray on beats 1 and 3 and muted orange on beats 2 and 4. A bright outline marks the cursor. Orange steps are hits on the current row. In **Wave Conflict**, choose Cancel, a temporary interruption with resume, Cut Bass or Replace. Resume needs a sustained bass note with time left. Replace can remove the previous event. Moving the hit is the safest way to keep both.

| Drum rack | Custom order | Noise rack |
|---|---|---|
| ![Drum rack](previews/guide/drums.png) | ![Custom order](previews/guide/drumOrder.png) | ![Noise rack](previews/guide/simpleNoise.png) |

![Roll counts in the drum Piano Roll](previews/guide/rollGrid.png)

## Note lanes

![Game Boy Color, velocity, pan and performance](previews/lanes-cgb.png)
![Game Boy monochrome views](previews/lanes-dmg.png)

![Drum rack in monochrome](previews/guide/drums-dmg.png)

In any drum Piano Roll, hold **Select** and tap **B** for Velocity. Tap **Select** again for Pan and keep tapping to cycle lanes. **B** returns to the same step. From the rack, hold **A** on a hit, release it, then press **Select**. The top grid shows relative pitch. Each column lines up with its control below. The highlighted column is the current step. **← →** moves, **↑ ↓** edits, **Select** cycles lanes and **B** goes back to the note menu. On a melodic note Select opens Velocity. On Bass, another Select reaches 808 Slide.

In the **808 Piano Roll**, hold Select and tap A anywhere along a note to toggle its slide. The arrow marks its start. The next pitched note is the target.

| Drum velocity | 808 slide | Selected slide |
| --- | --- | --- |
| ![Drum velocity](previews/guide/directVel.png) | ![Slide in the piano roll](previews/guide/slideRoll.png) | ![Selected slide](previews/guide/slideSelected.png) |

**808 Slide** shows how long each note should sound. Move the cursor anywhere inside a long note to read the programmed start, end and length in steps. Up or Down toggles the slide at that note’s start. The lower line shows the next pitched note in the pattern. With no target, Free Rise keeps the original upward bend. **NOTE** is the programmed length. **EST** and the bar estimate the audible steps from sample size, pitch, tempo and the slide ramp, capped at the note length. Early cuts and silence in the recording can shorten the sound further.

![Short sample on a long note](previews/guide/sampleEnd.png)

**Fill** and **Alt Pan** show the current row above the proposed result. A applies it. On Fill, an X marks a conflicting step. On Alt Pan, A means automatic pan, C means center and L/R mean left/right.

| LANE VELOCITY | LANE PAN | LANE3 |
|---|---|---|
| ![LANE VELOCITY](previews/guide/laneVelocity.png) | ![LANE PAN](previews/guide/lanePan.png) | ![LANE3](previews/guide/lane3.png) |

| Lane | What changes |
|---|---|
| Velocity | Intensity from 0 to 15. Use quieter hits for ghosts. |
| Pan | AUTO follows the channel mixer. LEFT, MID and RIGHT override it on this hit. The three vertical positions are L, C and R. Use headphones for stereo. |
| Pitch | Step tuning from 1 to 63. 25 is the default. Noise changes in coarser steps than a sample. |
| Chance | 100% plays every pass. 50% lets the engine skip the hit on some passes. |
| Roll | 1 plays once, 2 doubles, 3 makes a triplet inside the step and 4 plays four hits. |
| Contour | FLAT, RISE or FALL shapes repeat volume. Choose a roll above 1 to hear it. |

| LANE4 | LANE5 | QUICK FILL |
|---|---|---|
| ![LANE4](previews/guide/lane4.png) | ![LANE5](previews/guide/lane5.png) | ![QUICK FILL](previews/guide/quickFill.png) |

**Storage trade-off.** A 50% chance and a rising or falling contour share the same space. Selecting one replaces the other. These modes have a minimum level of 1. Pan and velocity are stored with the step. Reusing the same pattern repeats its settings. Use **Make Unique** for a single variation in the playlist.

| Batch lane | Press A to apply |
|---|---|
| Fill 2, Fill 4, Fill 8 | Add hits every 2, 4 or 8 steps, skipping existing hits and blocked positions. |
| Alt Pan | Alternate left and right across the hits. |
| Humanize | Write small changes to velocity and pitch. Use Undo to revert. |

**ALL** targets this row in the current pattern. **RANGE** targets a selection made on that row with Select + Copy. These commands do not change unrelated rows.

| Drum piano roll | Triplet | Per-hit pan |
|---|---|---|
| ![Drum piano roll](previews/guide/percpiano.png) | ![Triplet](previews/guide/triplet.png) | ![Per-hit pan](previews/guide/notePan.png) |

## Piano roll

Move over any part of a melodic note to read its pitch, programmed length in steps (**L**), velocity (**V**) and repeat count (**X**). For example, **C3 L04 V15 X3** means a four-step C3 at full velocity with three triggers. The sample itself may finish sooner. A shaded tail marks the end of a sustained note. The hollow guide shows a note from another track.

| Color | Monochrome |
|---|---|
| ![808 with a roll and slide](previews/guide/melRoll23.png) | ![The same 808 in DMG mode](previews/guide/melRoll23-dmg.png) |

### Record a live take

| Game Boy input | MIDI keyboard |
|---|---|
| ![Live recording](previews/guide/recordTake.png) | ![MIDI recording](previews/guide/midiTake.png) |

1. Stop playback. Open the Key, Pluck or Bass piano roll. Hold **Select** alone until the controls appear, release it and press **Start**. The pattern loop starts immediately.
2. **↑ ↓** changes pitch and **A** plays a one-step note. **← →** chooses a 1/16, 1/8 or 1/4 grid. The monitor responds immediately and the onset is stored on the nearest grid point. A new onset at the same step replaces the previous note.
3. For a keyboard, first select **Settings → Link → MGB In** and connect a compatible MIDI-to-Link interface. During a take, keyboard channel 1 or the armed part’s own channel feeds that part. Key, Pluck and Bass correspond to channels 1, 2 and 3. MIDI captures pitch, velocity and held duration, limited by the next note or pattern boundary. Play one note at a time. The scale guide applies to the D-pad. MIDI keeps chromatic input within the playable range.
4. **B** or **Start** ends the take. Hold **Select** and tap **←** after help opens to undo the whole take. Save Song to keep the result.

**Undo capacity.** One undo and one redo use dedicated storage. Up to ten more snapshots share unoccupied song slots 8–17 across both directions. Saving songs takes priority. A new edit clears redo. Loading or creating a song clears history.

**Testing.** The emulator tests inject serial Note On and Off messages and check the recorded pitch, duration and velocity. The latency probe checks pulse activation after A, excluding controller, audio buffering and speaker delay. Real Link adapters and physical consoles still need testing.

### Rolls on pitched notes

On Harmony, Melody or Bass, put the cursor within a note. **Hold Select first, then tap B** to cycle ×1, ×2, ×3 and ×4. ×1 removes the roll. The number at the start marks the total strikes in the first step. The last strike continues for the remaining note length. On 808, Select + A still toggles slide independently. Roll numbers stay on their own notes.

| Harmony triplet | Bass WAV triplet | 808 triplet and slide |
|---|---|---|
| ![Harmony](previews/guide/melRoll00.png) | ![Bass](previews/guide/melRoll20.png) | ![808](previews/guide/melRoll23.png) |

Drum Piano Rolls keep Select + left/right for rolls. On pitched tracks these directions change the note length brush. Pressing B before Select opens Edit Tools.


| PIANO | MELODY | PROPERTIES |
|---|---|---|
| ![PIANO](previews/guide/piano.png) | ![MELODY](previews/guide/melody.png) | ![PROPERTIES](previews/guide/properties.png) |

Move the cursor with the D-pad. **A** paints a note. Hold **A** anywhere on a note to edit its length, velocity, slide, roll and pitch. **B + A** erases it. The ruler shows the current step (S01–S16). The horizontal guide follows the selected key. Short dim marks indicate occupied steps. Ghost marks follow the lengths of notes on other melodic channels. They stay behind your own notes. On an 808, Select + A toggles the slide. The triangle in the upper-right corner of the next pitched note marks the slide destination. A lone rising bend has a caret on the ruler.

**Repeat brush**. On a free melodic step, hold Select and tap B to cycle ×1–×4 for new notes on that track. Set ×3 to paint triplets. Over an existing note the same command only changes that note. On drums use Select + Left/Right.

**Quick phrases**. Open Edit Tools with B + Select and choose Select. Extend the range with Left/Right. Up prepares a duplicate next to the original when space allows. Down prepares a move. Position it with Left/Right or jump by its length with Select + Left/Right, transpose with Up/Down, then press A to apply or B to cancel.

| Triplet brush | Select a phrase | Automation ramp |
| --- | --- | --- |
| ![Triplets](previews/guide/rollPaint.png) | ![Selection](previews/guide/selection.png) | ![Automation](previews/guide/autoRamp.png) |

**Instrument → Automation**. Adjust a step with Up/Down and hold A with Left/Right to draw. A + Up or Down draws a ramp from the cursor to maximum or minimum at the end of the pattern.

Dim scale rows cannot be painted.

| Shortcut | Action |
|---|---|
| B + ↑ ↓ | Change note length |
| Select + ← → | Set the brush to 1, 2, 4, 8 or 16 steps |
| Select + ↑ ↓ | Shift the melodic view by an octave |
| Select + A | Toggle slide on a melodic note. On an empty step, cycle the sound where available. |
| B + ← → | Change pattern |
| B + Start | Open Pattern Bars |
| B + Select | Open Edit Tools |

| PAT BARS | LONG | BEAT FX |
|---|---|---|
| ![PAT BARS](previews/guide/patBars.png) | ![LONG](previews/guide/long.png) | ![BEAT FX](previews/guide/beatFx.png) |

In **Pattern Bars**, A cycles 1, 2, 3, 4, 8 and 16 bars. Use ← → to pick a bar and ↑ ↓ to assign a pattern. Move past step 16 to continue into the linked bar. Two bars pointing to the same pattern share edits.

**Select** cycles the **Half Time** targets for the highlighted pattern everywhere it plays. **K+P** groups Key and Pluck, **BAS** is Bass and **DRM** is Drums. You can combine all three groups or choose **OFF**. Each selected group stretches steps 1–8 across the full bar. Key and Pluck drop an octave where possible. Bass and Drums keep their pitch. Unselected groups keep the original rhythm. Steps 9–16 are preserved. Duplicate the pattern first for a one-off variation. The live Half Time effect still acts on the whole beat.

![Four bars](previews/guide/chainFour.png) ![Playlist arrangement](previews/guide/arrangement.png)

In **Beat FX**, choose a preset with ↑ ↓ and press A to apply it.

### Copy a phrase

| SELECTION | PASTE | EDIT TOOLS |
|---|---|---|
| ![SELECTION](previews/guide/selection.png) | ![PASTE](previews/guide/paste.png) | ![EDIT TOOLS](previews/guide/editTools.png) |

1. Open **Edit Tools → Select + Copy**. Extend the range with ← → and press A.
2. Open the destination channel or pattern and choose **Paste Here**. Move the outline with ← → and transpose with ↑ ↓.
3. Press **A** to write or **B** to cancel. Use **Move Range** to relocate a phrase or **Copy Row** for the whole line.

The same menu handles undo, redo, pattern copy, paste and duplication, drum rack copy and paste, song naming and Beat FX. Duplicate uses the next pattern, so check the destination first.

### Groove and key

| GROOVE | TRANSPOSE | DEGREES |
|---|---|---|
| ![GROOVE](previews/guide/groove.png) | ![TRANSPOSE](previews/guide/transpose.png) | ![DEGREES](previews/guide/degrees.png) |

Use ↑ ↓ to choose Swing, Human, Scale or Key and ← → to adjust. For key or scale changes, open the preview with A. **Transpose All** moves pitched parts by semitones. **Adapt Scale** maps notes by scale degree. Press Start to hear the result, A to apply or B to cancel. These changes cover the pulses and pitched WAV bass, including the 808.

## Sound design

**Pulse patches.** PU1 and PU2 each offer nineteen sounds. Soft Pad, Glass, Brass and Stab combine a pulse width with their own attack, decay, sustain and release settings. Scroll to audition with Auto Preview on. Press A to load and edit, or B to leave without replacing the current envelope. Hold A to favorite a patch. The browser remembers the last loaded pulse selection per voice.

![Pulse presets](previews/guide/pulsePad.png)


| BROWSER | BASS808 | BASSWAV |
|---|---|---|
| ![BROWSER](previews/guide/browser.png) | ![BASS808](previews/guide/bass808.png) | ![BASSWAV](previews/guide/basswav.png) |

In **Change Sound**, switch banks with ← → and sounds with ↑ ↓. Tap A to load. On pulse and WAV oscillator banks, hold A to mark a favorite and press Select to recall it. On samples and Noise, press Select to open **Sample Library**. Use the D-pad and A to open a group. In the sound browser, hold A to toggle the bank favorite. For samples and Noise press Select twice to recall it. With playback stopped press A and Start together to audition without loading. Startup previews the system sound when playback is stopped.

| Sample groups | Effects | Vocal slots |
|---|---|---|
| ![Library](previews/guide/sampleLibrary.png) | ![FX](previews/guide/fxGroup.png) | ![Vocals](previews/guide/vocals.png) |

### Editing bass

In **Bass Sound**, switch between **808s** and **Bass WAV** with ← →. Choose a sound with ↑ ↓. Tap **A** to load it and open its editor. **B** returns to the rack or editor you came from. For the current sound, use **Instrument → Wave / ADSR**.

| 808 sample | Envelope | WAV oscillator |
|---|---|---|
| ![808](previews/guide/edit808.png) | ![ADSR](previews/guide/env808.png) | ![Bass WAV](previews/guide/editBassWav.png) |

- **↑ ↓** selects a parameter. **← →** edits it. **A** auditions when stopped. **Select** cycles tabs. Tap it twice from OSC for modulation and presets.
The bass editor shows all seven controls below the waveform. The bottom slider follows the selected numeric control.

In Bass OSC / ADSR press **Up** from Sample or Shape to highlight **ENG**. Use **← →** to choose PCM, WAV or PU1. Press **A** to audition the selected engine. Changing the sample on the Sample row previews it automatically. **↓** returns to Sample, Shape or Duty. PU1 gives Bass the first pulse channel and frees WAV for drums. The rack skips Harmony while its notes are stored. Choose WAV or PCM to hear Harmony again.

| Sine in Bass WAV | Pulse duty | Harmony reserved |
|---|---|---|
| ![Sine](previews/guide/bassSine.png) | ![Pulse](previews/guide/pulseDuty.png) | ![Lock](previews/guide/harmonyLock.png) |

**Bass WAV** has 24 choices. Try Sine (04) or Deep Sub for a smooth low end, Acid or Growl for sharper harmonics, or Draw Wave (24) for your own waveform. Back up your save before upgrading. Older ROMs may reject songs using the new waveform IDs or PU1 bass.

Existing notes keep their pitches and timing. Slides use the PCM 808 engine.

| Sample engine | Native oscillator | Bass with Noise kick |
|---|---|---|
| ![PCM](previews/guide/sampleEngine.png) | ![WAV](previews/guide/nativeEngine.png) | ![Overlapping bass](previews/guide/bassOverKick.png) |

- **808 PCM** lets you change the sample, level and ADSR. The envelope controls playback volume, including with Drive enabled. The recording still ends at its natural end. When ADSR is off the original 808 decay applies.
- **Bass WAV** lets you change Shape, Level and ADSR. Press **Select + A** on a native shape to open WAV Design. Pick a waveform and press A to draw it. Drawing replaces the oscillator waveform, not the PCM recording.
- Adjusting Attack, Decay, Sustain or Release automatically enables ADSR. The two bass modes share one envelope.

| OSC | MOD NEW | MOD SAVE |
|---|---|---|
| ![OSC](previews/guide/osc.png) | ![MOD NEW](previews/guide/modNew.png) | ![MOD SAVE](previews/guide/modSave.png) |

In the sound browser, ← → switches between PU1 and PU2. Tap A to load a pulse or bass preset and open OSC / ADSR. Hold A to toggle a favorite. Selecting a noise sound opens NOISE OSC after assignment.

### Sound Designer

Open **OSC / ADSR** from a melodic instrument. Tap **Select** to cycle through the tabs. Hold it for help. **B** returns to OSC from a tab. **Start** controls playback.

| OSC · source | ENV · envelope | MOD · modulation |
|---|---|---|
| ![Pulse oscillator](previews/guide/designOsc0.png) | ![Envelope graph](previews/guide/designEnv0.png) | ![Tone and modulation](previews/guide/designMod0.png) |

| SEQ · pulse | SEQ · native WAV | FX · quick patterns |
|---|---|---|
| ![Pulse width](previews/guide/designSeq0.png) | ![Wave selection](previews/guide/designSeq2.png) | ![Motion stamps](previews/guide/designFx0.png) |

The four faders show steps 01–04. Each handle indicates 100%, 50%, 25% or 0% of the current level. The letter below shows stereo routing. A dash follows the channel pan.

**Try a moving sound.** Paint a long note on a sustained pulse, open FX, choose **Ping Pong** and press **A**. Listen in stereo. Press **B**, then tap **Select** three times to open SEQ. Set **Step** to 02 and change **Level** to Half. Start playback and hear how the second step sits behind the first.

* **ENV** shows attack, decay, sustain and release. Editing any of the four enables the envelope.
* **SEQ** restarts on each note. Pick one of four steps with ← → on the Step row. Set level to Full, Half, Quarter or Cut. Pan follows the channel with Base or overrides it with Left, Right or Center. Time shares the arpeggio clock and runs in seconds.
* **Duty** on pulse voices starts from the oscillator width. Steps 2–4 use offsets from that width. On native WAV, step 1 edits the oscillator and the remaining steps can follow it or switch to sine, saw or square. Abrupt wave changes can click.
* **FX** replaces the motion sequence when you press **A**. Ping Pong alternates stereo sides, Chop gates alternate steps, Pump rises in level and Orbit changes level, position and timbre. Acid Bass, Plugg Key and Trap Sub set the oscillator, motion speed and four levels with stereo routing. The small symbols beside 01–04 show each step’s pulse width or WAV shape. An asterisk marks other base waves. Clear Seq removes the sequence. Use Motion Off in SEQ to bypass it while preserving the steps.
| Acid Bass | Plugg Key | Trap Sub |
| --- | --- | --- |
| ![Acid](previews/guide/preset1.png) | ![Plugg](previews/guide/preset0.png) | ![Trap](previews/guide/preset10.png) |

* **MOD** includes Save Preset and Load Preset. Choose a tone before editing the sequence. Changing tones resets the envelope and motion. For a sampled 808, Select cycles through OSC, ENV and MOD. Noise retains its dedicated editor.

In **OSC / ADSR**, move with ↑ ↓, change a value with ← → and audition with A. Tap Select to advance to the next Sound Designer tab. Select + ← → changes the synth. Attack sets how quickly the note rises, decay brings it down to sustain, and release sets the tail.

| PULSE LAB | PULSE TUNE | SIMPLE DRAW |
|---|---|---|
| ![PULSE LAB](previews/guide/pulseLab.png) | ![PULSE TUNE](previews/guide/pulseTune.png) | ![SIMPLE DRAW](previews/guide/simpleDraw.png) |

PU1 and PU2 have four pulse widths (12.5%, 25%, 50%, 75%). Try a tone preset, then adjust PWM, detune, vibrato, LFO rate, arpeggio and octave. Random generates settings. Reset restores defaults. Save Preset and Load Preset reuse a sound.

### Design a four-step arpeggio

Open **OSC / ADSR** on PU1, PU2 or a synthesized bass. Tap **Select** twice to open **MOD**, move to **ARP**, choose **TBL** with ← → and press **A**. For a sampled 808, switch the bass engine to WAV first.

| Modulation | Minor arpeggio | Custom bass |
|---|---|---|
| ![Choose TBL](previews/guide/arpMenu0.png) | ![Minor chord](previews/guide/arpEditor0.png) | ![Bass voicing](previews/guide/arpCustom2.png) |

1. Choose **Minor**, **Major**, **Sus 4** or **Open 7**. The first step always plays the note you painted. The numbers above the bars are semitone offsets.
2. Set **Time** from 1/32 to 1/4 second per step. This clock uses seconds, independently of BPM.
3. Edit steps 2, 3 and 4 with ← →. Try **Minor**, **1/16S** and **+00 +03 +07 +12** on a long note. Short envelopes can cut the sequence off early.
4. Press **A** to audition while stopped. **B** returns to ARP. Use **Save Preset** to reuse the sound. Choosing another tone replaces the modulation settings.

Each note restarts the pitch sequence. The four pitches share one hardware voice. This editor controls pitch, with PWM and vibrato available in the modulation panel.

![Arpeggio editor in monochrome](previews/guide/arpCustom0-dmg.png)


| WAVE SINE | WAVE TRI | WAVE EDIT |
|---|---|---|
| ![WAVE SINE](previews/guide/waveSine.png) | ![WAVE TRI](previews/guide/waveTri.png) | ![WAVE EDIT](previews/guide/waveEdit.png) |

**Select + A** on a pulse opens the wave picker. Confirming a sine or triangle replaces the **Bass WAV drawing** and leaves both pulses intact. In WAV Draw, Select + A opens the 32-point editor. Pick a point with ← →, adjust its height with ↑ ↓, hold A while moving to paint and tap A to listen. B returns to channels and Select opens the piano roll.

| Envelope release | Sample settings | Scale guide |
|---|---|---|
| ![Envelope release](previews/guide/simpleRelease.png) | ![Sample settings](previews/guide/scopeSample.png) | ![Scale guide](previews/guide/scale20.png) |

## Playlist

**Start** follows playback automatically. The Playlist switches four-bar pages as the song advances. In the Channel Rack, Piano Roll and Drum Rack, a moving square on the ruler shows the current step. Song playback follows the pattern for each track. Compact previews keep the playhead responsive. **REST** means there is no clip for this track.

Stop without editing to return to your original position. Use the D-pad or A to take control while the song keeps playing. Stop and start again to resume following.

| Three linked bars | Paint Track | Drum selection |
|---|---|---|
| ![Bar assignments](previews/guide/threeBars.png) | ![Linked clips](previews/guide/threePlaylist.png) | ![Track colors](previews/guide/colorDrums.png) |

On Game Boy Color, Key stays green, Pluck blue, Bass purple and Drums orange. The arrow shows the selected clip. A custom pattern color appears as a small tag beside the length readout.


| PLAYLIST | CLIPS | UNIQUE |
|---|---|---|
| ![PLAYLIST](previews/guide/playlist.png) | ![CLIPS](previews/guide/clips.png) | ![UNIQUE](previews/guide/unique.png) |

**Map** shows all 16 bars. The orange square locates the cursor. The four columns below it are the current page. Each clip has a pattern number and a miniature step preview. Empty cells have an outline. **Bar** shows the current position and **Len** shows the song length. **Out** marks a position beyond that length.

Move across bars and down tracks. **A** paints, **B + A** clears a clip and **B + Start** opens it. Change pattern with B + ← → and length with B + ↑ ↓. Select opens the menu.

Hold A for **Clip**. Paint Track places the linked bars on the selected track. Paint All does the same on every track. Both replace destination clips up to the end of the 16-bar playlist. Split by Channel separates parts. Copy, Move, Paste, Delete and Open Clip operate on the selected clip. Adjust Length, Name (← → changes the letter, A advances) or Color. After Copy, select Paste and use **← →** to choose **Linked** or **New Copy**. Linked reuses the pattern, so editing one occurrence updates both. New Copy uses a free pattern and keeps the original intact. **Make Unique** also separates an existing clip.

| 808 slide | Fill every two steps | Alternate pan |
|---|---|---|
| ![808 slide](previews/guide/slideDetail.png) | ![Fill every two steps](previews/guide/lane6.png) | ![Alternate pan](previews/guide/lane9.png) |

## Mixer

| STRIP | SUBMIX | BASS FX |
|---|---|---|
| ![STRIP](previews/guide/strip.png) | ![SUBMIX](previews/guide/submix.png) | ![BASS FX](previews/guide/bassFx0.png) |

Move between Master, PU1, PU2, Bass and Drums with ← →. Adjust with ↑ ↓. Tap A to cycle through volume, pan, mute, solo, submix and live effects. Hold A to open a strip. **Submix** shows active rows. Use ↑ ↓ to pick a row, ← → for level, A for mute and Select + ← → for pan. These are song-wide settings. **15 C** means maximum volume and center pan. Per-hit pan overrides the row for that hit.

| SCOPE808 | SCOPE SCROLL | SCOPE WAV |
|---|---|---|
| ![SCOPE808](previews/guide/scope808.png) | ![SCOPE SCROLL](previews/guide/scopeScroll.png) | ![SCOPE WAV](previews/guide/scopeWav.png) |

Bass FX controls drive, glide and decay. Ducking lowers bass around a kick. Crossfade smooths transitions. Both are playback settings and still share the single WAV voice. Use ↑ ↓ to scroll below the waveform, ← → to edit, A to test and B to exit.

| SCOPE PULSE | SCOPE DRUMS | SCOPE NOISE |
|---|---|---|
| ![SCOPE PULSE](previews/guide/scopePulse.png) | ![SCOPE DRUMS](previews/guide/scopeDrums.png) | ![SCOPE NOISE](previews/guide/scopeNoise.png) |

The strip follows the sound source. A pulse shows duty, an oscillator bass has its envelope, a sampled drum has a sample selector and Noise has its own controls.

| VELOCITY | AUTOMATION | MONITOR |
|---|---|---|
| ![VELOCITY](previews/guide/velocity.png) | ![AUTOMATION](previews/guide/automation.png) | ![MONITOR](previews/guide/monitor.png) |

For **Velocity** and **Automation**, ← → selects a step, ↑ ↓ changes its value and A + ← → draws across steps. Select + ↑ ↓ changes channel and Select + ← → changes pattern. Use the drum note lanes for individual drum hits.

![All eight windows](previews/guide/windowList.png)

**SELECT → Monitor** opens the stereo diamond. Use ← → to choose MIX, PU1, PU2, WAV or NOI. Press ↑ or ↓ to switch between the diamond and two waveforms. Press A on either view to expand it. B restores the meters. In full screen, A freezes or resumes the display while the song continues. START toggles playback and B returns.

| Stereo diamond | Left and right waveforms | Full screen |
|---|---|---|
| ![Stereo diamond](previews/guide/monitor.png) | ![Stereo waveforms](previews/guide/stereo.png) | ![Full screen](previews/guide/diamondFull.png) |

Centered sounds cluster on the vertical axis. Panned sounds spread to either side. APU indicates changing digital channel readings on CGB. SIM uses a modeled trace, including on DMG.

Each bar tracks the strongest active voice routed to that side. PK holds the peak briefly. RMS uses the last eight envelope readings. Both are relative dB estimates referenced to level 15. They cannot measure clipping, calibrated output levels or sample-accurate RMS.

In Settings, choose Studio, Classic or DMG under Theme to change the color scheme on CGB.

## Performance

| DJ | SCENE | PERFORMANCE |
|---|---|---|
| ![DJ](previews/guide/dj.png) | ![SCENE](previews/guide/scene.png) | ![PERFORMANCE](previews/guide/performance.png) |

Open **DJ / Link** from the project menu. Use ← → to pick a pattern and A to queue or cancel it. Move down to a track and press A to mute it. Select + ↑ changes the cue interval between a bar, half bar, quarter bar and step. Select + ↓ switches to song scenes. Select changes link mode.

Press **A + Select** together for Performance. Pick a scene with ← →, cue it with Select, choose an effect with ↑ ↓ and hold A to perform Stutter, Roll ×4, Tape Stop, Half Time or Cut. Release to return to the groove. B returns to DJ.

| LIVE FX | SETTINGS | MEMORY |
|---|---|---|
| ![LIVE FX](previews/guide/liveFx.png) | ![SETTINGS](previews/guide/settings.png) | ![MEMORY](previews/guide/memory.png) |

In **Live FX**, hold A for Stutter, ← for Roll ×4, → for Tape Stop or ↑ for Half Time. **Settings** controls automatic preview, profile, startup menu and link mode. Select opens **Memory** to check used song slots and patterns.

| HOST | MIDI | MONITOR BAR |
|---|---|---|
| ![HOST](previews/guide/host.png) | ![MIDI](previews/guide/midi.png) | ![MONITOR BAR](previews/guide/monitorBar.png) |

Use **Off** for standalone playback. GB Host sends clock and GB Follow listens. Pair one host with one follower. MGB In, LSDJ Out and Sync In are separate modes. Check cable direction and adapter firmware before a set. Physical link timing and MIDI interoperability still need hardware testing.

## Pocket Worm

Open **More / Shortcuts** and use ← → to reach **Pocket Worm** (topic 33). From topic 01, press ← once. You can enter the code right on that page.

![Pocket Worm shortcut](previews/guide/wormShortcut.png)

| FRUIT | PAUSE | FRUIT DMG |
|---|---|---|
| ![FRUIT](previews/guide/fruit.png) | ![PAUSE](previews/guide/pause.png) | ![FRUIT DMG](previews/guide/fruit-dmg.png) |

From the title or any DAW window, enter **↑ ↑ ↓ ↓ ← → ← →**. With the internal clock, a stopped song starts playing. Steer with the D-pad, eat fruit to grow and avoid the walls and your tail. The worm speeds up as you score. Your best score is saved.

**A** pauses, resumes or retries after a crash. **Start** controls only the music. While moving, **Select** toggles automatic steering. While paused, **Select** opens **Settings**. Use ↑ ↓ to choose No Walls, Speed or Top 5. Use ← → to change a value or A to open Top 5. B returns to the paused board. A resumes. **B** returns to the previous window and leaves the music running. From the title it returns to the normal startup menu or rack. The normal arrow sequence can also navigate the current editor. To keep it from editing values, press Select + B + Up together for the first Up, release B, hold Select through the remaining seven directions, then release Select.

### Speed and records

Press **A** to pause a manual game. Press **Up** to open **TOP 5 / SPEED**. Use **Left / Right** to choose **SLOW**, **NORMAL** or **FAST**. Press **B** to return, then **A** to resume. Your speed stays selected across maps and retries until you leave Pocket Worm. Automatic play follows the music.

Every eighth fruit in manual play wears a golden crown and scores two points. It still counts as a single fruit toward the map goal. The **FOOD** column shows fruit counts. Highlight a run to see its **PTS** and **MOVES**. The five goals remain 10, 20, 30, 40 and 50 fruit.

Finish a map to see **RUN** and **PB** (personal best) in minutes and seconds. Each map keeps one fastest clear across all speeds. Pausing and reading the leaderboard stop the clock. On the final map, **A** returns to the first map and **B** returns to the DAW. **START** controls the music throughout.

| Every eighth fruit | Top 5 and speed | Final celebration |
| --- | --- | --- |
| ![Crowned fruit](previews/guide/wormGold.png) | ![Worm speed and best time](previews/guide/wormTimes.png) | ![All five maps cleared](previews/guide/wormVictory.png) |

### Maps and local scores

| 1 · Lines | 2 · Gates | 3 · Beats |
|---|---|---|
| ![Lines](previews/guide/wormMap1.png) | ![Gates](previews/guide/wormMap2.png) | ![Beats](previews/guide/wormMap3.png) |
| 4 · Cross | 5 · Maze | Maze on DMG |
| ![Cross](previews/guide/wormMap4.png) | ![Maze](previews/guide/wormMap5.png) | ![Monochrome](previews/guide/wormMap5-dmg.png) |

Pocket Worm starts in **Classic**, an endless score run. **A** pauses and **→** selects Lines, the first challenge. From Classic, **←** jumps to your highest unlocked map. Press **A** to play. Changing maps starts a fresh run.

| Board | Fruit in one run | What changes |
| --- | ---: | --- |
| Lines | 10 | Two horizontal walls vary in length and position. |
| Gates | 20 | Four columns leave an open lane through the middle. |
| Beats | 30 | Eight vertical bars vary in height like level meters. |
| Cross | 40 | Four crosses leave room to turn near the side doors. |
| Maze | 50 | Four rows have alternating openings. |

Each goal counts fruit on that board alone. A new selection, retry or automatic advance generates a layout. Pausing, checking scores or toggling No Walls preserves the board. The starting lane and outer ring stay free of obstacles. Returning players keep maps unlocked under the previous 11-fruit rule. The 10–50 progression uses the same leaderboard space. Keep a backup before opening a newer save in an older build.

The controls remember two turns in order. Speed increases gradually and levels off as your worm gets longer. **START** continues to control the music. Fruit changes color after each bite on Game Boy Color. Ordinary fruit scores one point. On the original Game Boy, look for the small stem.

| PU1 · Green | PU2 · Blue | Bass · Purple | Drums · Orange |
| --- | --- | --- | --- |
| ![Green fruit](previews/guide/wormFruit0.png) | ![Blue fruit](previews/guide/wormFruit1.png) | ![Purple fruit](previews/guide/wormFruit2.png) | ![Orange fruit](previews/guide/wormFruit3.png) |

Reach the goal to unlock the next map. After a short celebration the next map starts automatically. Press **A** to skip the wait or **↑** to open the leaderboard and hold the transition. Clear Maze to finish. You can replay any unlocked board with **← →** while paused. Progress comes from the saved high scores. Classic and automatic play are separate.

| Next goal | Level complete |
|---|---|
| ![Locked map](previews/guide/wormLocked.png) | ![Unlock](previews/guide/wormUnlocked.png) |

**↓** during pause or after a run toggles **No Walls** for the session. With walls on, Cross has openings halfway up both sides. Maze has two pairs, near the top and bottom. Pass through a gap to appear on the opposite edge in the same row. With **No Walls**, all four edges are open. The inner obstacles and your tail still block you. **Select** toggles automatic play on an open Classic board.

| Side doors | Toggle in pause | No Walls |
|---|---|---|
| ![Maze doors](previews/guide/wormDoors.png) | ![Edge setting](previews/guide/wormOpen.png) | ![Borderless play](previews/guide/wormOpenPlay.png) |

| Local Top 5 | Name entry | Monochrome |
|---|---|---|
| ![Scores](previews/guide/wormRank.png) | ![Sign a score](previews/guide/wormName.png) | ![DMG scores](previews/guide/wormRank-dmg.png) |

- **↑** while paused or after a run opens the current board's **Top 5**. **↑ ↓** selects a score to see the moves. **B** goes back one screen.
- When you make the Top 5, the worm celebrates your rank and score. Press **A** to enter a name or **B** to keep the current name. B from the leaderboard returns to the result screen.
- Finishing a manual run with at least one fruit records a qualifying score automatically. More fruit wins. Fewer moves breaks ties. Automatic play earns no scores. The earlier Classic record appears as **LEGACY**.
- Open **Top 5** during a pause to set your name in advance. You can also sign a new score before the next map starts, retrying or leaving. Press **A**, choose each character with **↑ ↓**, move with **← →**, then press **A** to save or **B** to cancel. Use up to 12 letters, numbers, spaces or hyphens. **PLAYER** is the default. Your chosen name is reused until you leave Pocket Worm.
- All six boards share 384 bytes of leaderboard data in the local SAV. Five map records use another 20 bytes. They stay with the save when you move individual songs in Studio.


## Files and builds

### Pocket DAW Studio for Windows

![Pocket DAW Studio RC12 with the factory sample bank](previews/studio-simple.png)

Run **Pocket-DAW-Studio.exe** (or **build/SampleStudio.exe** after compiling). Studio opens the RC12 factory ROM from the EXE. Choose **Open ROM** to load a different cartridge, especially if your songs use custom samples. Drag a .gb or .sav file onto the window to open it.

#### F1 · Samples

1. Choose a bank on the left. Click the sound name above the waveform or use the left and right arrows to change slots. **CGB** and **DMG** preview the two stored versions at 4,096 Hz and 2,048 Hz. The edit applies to both versions.
2. Drag the orange endpoints on the waveform to trim. Drag the gain and fade faders or use the mouse wheel for smaller changes. **A** plays the current slot dry. **B** plays the pending edit. **Loop** repeats the preview. The playhead shows elapsed preview time.
3. Press **Enter** or **Apply** to commit the edit in memory. **Reset** clears pending controls. **Ctrl+Z** clears a pending preview first, then undoes committed changes. **Ctrl+Y** restores them. History holds 24 changes for this ROM. **Save WAV** writes the edited version at the selected preview rate.
4. Choose **Open WAV** for a one-off replacement. To build a collection, use **+ Add WAV** or drop WAV files onto the window to copy them into the current library folder. Duplicate names get a suffix. Select a file, press **Listen**, then **Use File** to review the target and any trimming. The wheel scrolls through longer lists. **Folder** changes the library root from Documents/Pocket DAW/Samples.
5. The 10 groups share 79 PCM slots. Kicks and Percs share a bank. Crash, FX and Vocals use separate ranges of another bank. The stock Vocal slots contain chip sounds until you import your own one-shots. The library selector can browse a different group while keeping the ROM destination fixed. Click **808 Root Frequency** to enter a pitched file’s root in Hz. **Startup** replaces the shared sound for Start, save and open.
6. **Export ROM** writes the working ROM and pending edits to a new file. Keep the matching ROM with your song backups. The samples live in the cartridge.

![Sample trim with reverse and a fade](previews/studio-edit.png)

#### F2 · Songs

![Songs and templates](previews/studio-1.png)

Use **Open SAV** to load a save or **New Save** for a blank archive. Select a song on the left and a template on the right to copy in either direction. **Move Up** and **Move Down** swap adjacent slots. Import or extract .pdaw files from either list. **Delete TPL** clears the selected template in memory. Choose **Export SAV** to write a new copy. Keep the original as a backup.

#### F3 · Convert

![MIDI, FLP, LSDj and audio rendering](previews/studio-2.png)

Choose the slot for .sav files. Each converter asks for its own input files. Export any unsaved changes in Songs before converting them.

Use **Ctrl+O** and **Ctrl+S** to open and export. They act on the save in Songs and on the ROM elsewhere. **Tab** and **Shift+Tab** move focus. **Enter** activates a focused button. **Space** plays or stops a sample and **Esc** stops playback or closes a menu.

### Export WAV stems on Windows

Open the matching 1 MiB ROM in Samples. In **F3 Convert**, choose the slot, click **Export 5 WAV Files**, select a .sav or .pdaw and name a new folder. Wait for the completion message before closing Studio. This function requires Node.js under Program Files. The emulator and its license are embedded in the EXE.

Studio plays one song cycle through the bundled CGB emulator and writes Mix, PU1, PU2, WAV and NOI as synchronized 44.1 kHz 16-bit stereo WAVs. Use the mix or the four stems, not all five simultaneously. These are hardware voices. A sample kick and a WAV bass may share a stem. All five passes run locally against a temporary copy. Use the ROM from this release or a sample-patched copy with the same memory layout.

### FL Studio 2026 bridge (experimental, Windows EXE)

1. Open the exact ROM used for your song in Samples. In **F3 Convert**, choose a save slot and click **Export FLP**. Select a .sav or .pdaw and give the output folder a new name. **Template** starts a blank Pattern 1 with the selected song's instruments. Studio reads the installed Minimal / Basic template from FL Studio 2026.
2. Keep the .flp, Base.pdaw and all WAV files together. Open the FLP and edit **Pattern 1** in the Piano Roll. Keep the 14 channel names intact. The drum rows share GB voices. The WAV and noise rows can interrupt other sounds on the same hardware voice.
3. Save in FL Studio and select **Import FLP** in Studio. Import the resulting .pdaw into a spare slot in a copy of your save. Audition it in the ROM.

**Limits.** Edited patterns support up to 16 4/4 bars at 40–240 BPM, using up to eight distinct patterns per playlist lane. Identical bars share a pattern. Use a sixteenth-note grid, monophonic voices and notes ending within a bar. Even subdivisions of 2, 3 or 4 strikes use the same pitch and first velocity. Drum hits share one velocity per step. Lengths round to sixteenths. Unchanged note data keeps the original song from Base.pdaw. Editing notes rebuilds the sequence and replaces its arrangement, per-step effects and automation. Playlist edits, plugins, mixer moves and edited WAVs do not transfer. PCM files use the loaded ROM bank. Pulse, wavetable and noise samples approximate the hardware. Playback envelopes, slides, timing and shared-channel cuts may differ.

Tested with an FL Studio 26.2.1 resave and the local fixture suite. The bridge reads FLP events directly. See the [PyFLP event reference](https://pyflp.readthedocs.io/en/stable/reference/events.html) for background on event types.

**F3 Convert** opens its own source files. MIDI import accepts formats 0 and 1, up to eight bars on channels 1–5 and 10. Export MIDI for a sequencer. Both LSDj conversion directions are experimental. Keep the originals and audition timing, effects and instruments after conversion.

### Mobile and hardware

On Android or iPhone, download the ROM above, open the mobile player and use **Proyectos → Abrir ROM .gb** to select the downloaded or patched build. Export a save before changing ROMs or clearing browser data. The bundled player ROM may differ from this branch.

This build uses a **1 MiB MBC5 ROM with 128 KiB battery-backed SRAM**. Use an emulator or cartridge with matching save support. Color and monochrome screenshots come from emulation. Real DMG, CGB and link hardware still need verification.

### Build from source

On Windows, install GBDK-2020, Python with Pillow and Node.js. Set GBDK_ROOT to the directory containing bin/lcc.exe. For the emulator test, set the "binjgb" key in tools/local.json to the GB Studio folder containing binjgb.js and binjgb.wasm. Run these commands from the repository root in PowerShell.

```powershell
./build.ps1
python tools/check_rom.py build/pocket-daw.gb
./editor.ps1
node tests/emulate.cjs dmg lanes
```

The ROM is written to **build/pocket-daw.gb**. The Windows editor uses the .NET Framework compiler and writes **build/SampleStudio.exe**. The public build uses the project's public audio assets.

## Screen reference

Use these alongside the walkthrough above. Hold **Select** in the ROM for shortcuts specific to the current editor.

[Back to controls](#reading-the-controls)


### Navigation and projects

| Songs shortcut | Settings shortcut | Song menu |
| --- | --- | --- |
| ![Songs shortcut](previews/guide/toolbarProject.png) | ![Settings shortcut](previews/guide/toolbarSettings.png) | ![Song menu](previews/guide/savePage.png) |

| Songs | Pattern contents | Tempo |
| --- | --- | --- |
| ![Songs](previews/guide/songCopy.png) | ![Pattern contents](previews/guide/patBars.png) | ![Tempo](previews/guide/tempo.png) |

| Mixer |
| --- |
| ![Mixer](previews/guide/mixer.png) |

### Drum editing

| Empty kit | Amen kit | Lower rows |
| --- | --- | --- |
| ![Empty kit](previews/guide/onlyKick.png) | ![Amen kit](previews/guide/amenDrums.png) | ![Lower rows](previews/guide/drumScroll.png) |

| Noise decay | WAV conflict | Roll brush |
| --- | --- | --- |
| ![Noise decay](previews/guide/kickDecay.png) | ![WAV conflict](previews/guide/conflict.png) | ![Roll brush](previews/guide/drumLab.png) |

| Painted rolls | Hit controls | Roll counts |
| --- | --- | --- |
| ![Painted rolls](previews/guide/hatRoll.png) | ![Hit controls](previews/guide/stepWindow.png) | ![Roll counts](previews/guide/rollNumbers.png) |

### Sound editing

| Acid | Draw Wave | Sine |
| --- | --- | --- |
| ![Acid](previews/guide/bassAcid.png) | ![Draw Wave](previews/guide/bassDrawList.png) | ![Sine](previews/guide/sineOsc.png) |

| Pulse bass | Modulation |
| --- | --- |
| ![Pulse bass](previews/guide/pulseBass.png) | ![Modulation](previews/guide/mod.png) |

### Shortcut pages

| Kick | Drum rows | Piano roll |
| --- | --- | --- |
| ![Kick](previews/guide/moreKick.png) | ![Drum rows](previews/guide/moreRows.png) | ![Piano roll](previews/guide/morePiano.png) |

### Stereo monitor

| Stopped | Master mix | Pulse 1 |
| --- | --- | --- |
| ![Stopped](previews/guide/monitorOff.png) | ![Master mix](previews/guide/xyMIX.png) | ![Pulse 1](previews/guide/xyPU1.png) |

| Pulse 2 | Wave | Noise |
| --- | --- | --- |
| ![Pulse 2](previews/guide/xyPU2.png) | ![Wave](previews/guide/xyWAV.png) | ![Noise](previews/guide/xyNOI.png) |
