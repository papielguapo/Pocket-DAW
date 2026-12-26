# Pocket DAW • Player’s manual

## Sound Edit

Playback now gets more time while the Channel Rack is being restored. Choose **Settings → Sound Edit** to switch between LIVE, AUTO and SOLO. In an isolated editor, START toggles the preview and B returns to the previous playback state. Keep LIVE selected to hear the arrangement while editing. AUTO isolates selected editors. SOLO also isolates individual mixer strips.

## First Beat

Press **Right** on Home to see eight lessons with example rhythms. From a project, press **SELECT**, move to **MORE / SHORTCUTS** and press **Down**. The guide checks the current pattern and opens at the first empty lane in the exercise. This check uses the default kick, snare and hi-hat slots, bass and melody. Custom drum assignments may differ. Press SELECT on a rhythm or note lesson to alternate between YOUR PATTERN and EXAMPLE. The guide leaves your notes untouched. Use **Left / Right** to browse, **A** to advance or **B** to return.

| First Beat | Example kick | Current pattern |
|---|---|---|
| ![First Beat](launch/first44.png) | ![Kick steps](previews/guide/beatKick.png) | ![Your pattern](previews/guide/beatLive.png) |

1. Choose **New Song**, select **Empty** and set the key and tempo.
2. Open **Drums → Drum Rack** and tap **A** on kick steps 01 and 09. Press **START** to hear the beat.
3. Add a snare and place hits on 05 and 13.
4. Add hi-hats on odd steps. Hold **A** on a hit to edit it.
5. Open **Bass → Piano Roll** and place notes on 01 and 09.
6. Try melody notes on 03, 07 and 11. Hold **SELECT** for Quick Edit, then tap **SELECT** for shortcuts.
7. Open **Playlist** from SELECT and press **A** to place a clip.
8. Open **Songs**, pick a free slot, save and wait for confirmation.

### Choose a guide

| Settings | Contextual tip |
|---|---|
| ![Beginner](previews/guide/guideBeginner.png) | ![More](previews/guide/learnTip.png) |

In **Settings → Guide**, use Left / Right or A. **Beginner** adds short explanations to More. **Standard** keeps the extended shortcuts. **Expert** keeps compact controls and fits six drum rows. **Engineer** keeps the compact layout and hides the bottom command panel. Press Select twice for shortcuts. To restore the panel, press Left on Guide to return to Expert. Existing Full and Basic settings map to Standard and Expert. **In Scale** in Song Setup controls which pitches you can place and works independently.

### Windows Studio

F1 opens Samples, F2 opens Songs and F3 opens Convert. Press F4 for help with the current page. In Songs, use Ctrl+F or Find First Empty Slot before importing. Ctrl+S exports a fresh SAV copy. Back up the original first.

### Demo cartridge

Extract the ZIP into its own folder. Keep Pocket-DAW.gb and Pocket-DAW.sav together. In OPEN SONG pick Lime Glass, Night Bus or Ion Trail. Use START in Playlist for the 16-bar arrangement.

![Lime Glass](launch/demo0.png)

### Save recovery

Keep a separate backup before writing. There are 20 slots sharing 240 sectors. A dense project may fill the pool before slot 20. If saving fails, keep the current session open and avoid overwriting other songs. Back up the entire save before managing slots.

Close the emulator before copying its battery file. Run `python tools/rescue45.py copy.sav` to check a v10 file. Run `python tools/rescue45.py copy.sav recovered.sav` to make a new file retaining readable slots. The tool removes invalid directory entries from that copy and keeps the first slot in a sector conflict. Restore missing songs from an earlier backup. It cannot reconstruct missing bytes or validate battery health.

## Transform

Hold **B**, tap **Select** for Edit Tools, then press **Up** from Undo and **A** on Transform. Use Up/Down to switch tools and Left/Right to set a value. A applies one edit. B cancels. Use Edit Tools → Undo or Redo for song edits.

### Piano Roll

Select a phrase first or use the entire 16-step row. The range shown above the tool is inclusive.

| Tool | Result |
| --- | --- |
| Legato | Extend notes up to the next onset or the end of the range. |
| Chop | Split sustained notes into notes of 1–8 steps, copying sound locks and velocity. |
| Flip Pitch | Mirror pitches between the lowest and highest notes. |
| Stretch | Double or halve timing within the range. No Room means that notes collide or extend beyond the range. |
| Transpose | Shift by up to 24 semitones in either direction, bounded by the instrument note range. |
| Scale Levels | Adjust velocities proportionally from 5% to 125%. Conditional steps keep their fixed level. |
| Condition | Trigger the cursor note or a selected range on every bar, every second bar or every fourth bar. Select narrows the range to the cursor. |

Conditions count transport bars from Play. The eight boxes show the trigger schedule. In Condition, press Start to delay all conditional steps by 0–3 bars, then A to apply the selected condition and global delay together. With Every 4 Bars, +00 plays bars 4 and 8, +01 plays 1 and 5. B cancels. The delay resets on load or New and stays outside song history. They use the step's articulation field, replacing its chance, contour and velocity with a full-level hit. Rolls and pan are independent. Changing velocity or articulation in the regular editor replaces the condition. In Drums, select a hit before opening Transform.

### Playlist

Select a melodic clip and open Transform. **Clip Transpose** shifts playback of this track at this position without rewriting the source notes. The shift stays with the slot when replacing its pattern. Set it to +00 to reset it. Available shifts are −12, −7, −5, 0, +2, +5, +7 and +12 semitones.

**Loop Brace** is a rehearsal control for the current Playlist bank. Place the cursor at the first bar, use Start to set the beginning, Left/Right to set the inclusive end, Select to toggle and A to confirm. Play in Song mode. Loop boundaries are temporary and do not alter Undo, the saved arrangement or the continuous ALL performance.

### Engineer display

Channel Rack, Drums, Piano Roll, Playlist and Windows show a moving Pocket Worm during playback. Stop playback to clear the footer. Switch Guide back to Expert for compact shortcuts.

## Continuous Playlist

Hold **A** on a Playlist slot to open **Clip**.

- **Paint Track** places the selected pattern on the current track only.
- **Paint All** places it on all four tracks, including silent parts.
- **Paint Active** uses the pattern under the cursor, or the selected pattern if the slot is empty. It writes only tracks with notes or drum hits. Other clips stay in place.

**RC43** · [Arrangement](#arrangement) · [Saving](#saving) · [Test notes](RC43.md)

1. Stop playback. Press **SELECT**, move to **Channel Rack** and press **↑** three times to reach **PAT**. Use **← / →** to choose P01–P16. P08 → P09 and P01 ← P16 cross banks. Finish any undo operation first. Changing banks clears the current selection and undo history.
2. In P01–P08, open **SELECT → Playlist**. Use **B + ← / →** to select a pattern in this bank and **A** to paint. **B + A** clears a clip. **B + ↑ / ↓** adjusts the length. Hold **SELECT** and tap **B** for Song Form and repeats.
3. Switch to P09–P16 and arrange the second part. For a first test, put P08 at the end of bank one and P09 at the start of bank two. The four tracks can use different patterns within each bank.
4. In Playlist, press **SELECT + START** together while stopped. **ALL 16** starts at the first bar of P01–P08, plays both arrangements in order and loops. It plays the assigned clips, not every pattern in numerical order. Unused positions inside the chosen length count as time.
5. Check **BAR** for position across both banks and **PASS** for repeats. The four columns show the patterns feeding PU1, PU2, WAV and NOI. A dash means an empty clip. **B** or **START** stops playback and restores the editor. Use **START** alone for local playback and live edits.

![Launch ALL](docs/rc43/launch39.png) ![Bank two](docs/rc43/cross39.png)

### Mix patterns from both banks

During ALL playback tap **A**. The song pauses and **ALL CLIPS** opens at the playing position. Use **← / →** to move between bars and **↑ / ↓** to select PU1, PU2, WAV or NOI. Hold **A** and tap **← / →** to cycle between P01–P16 and a rest. A plus marks an override. The status row shows whether the selected cell is LOCAL or PINNED. Tap **SELECT** to restore the local assignment. **START** restarts at this bar and **B** returns to the local editor. Changes are kept in the current project. Save in Songs before switching projects.

![Pinned clip editor](docs/rc43/grid40.png) ![Original Game Boy](docs/rc43/grid40-dmg.png)

For example, set PU1 to P03, PU2 to P16, WAV to P12 and NOI to P01. Edit the source notes in their original banks. ALL CLIPS changes routing only. The local Playlist continues to display the underlying clips. Adjust each bank's length and repeats in the local editor.

If ALL does not open, stop transport, disable Link, clear queued scenes and release live effects. Use a fresh or compressed save. Legacy saves only expose eight patterns.

## Editing by scope

Press **A** on a channel in Channel Rack. The heading above the list tells you what you are editing. The pointer marks the current row on DMG and Color. In Quick Edit, the channel name keeps its instrument color. White labels and cyan values turn orange on a gray strip when selected. The gap below the drum controls separates one-shot parameters from navigation.

| Where | What changes |
|---|---|
| Channel → Change Sound | Browse instruments. Check the destination before applying One Sound. |
| PU1 / PU2 → Sound FX | Open the FX tab of the sound designer. These are modulation presets for the selected pulse. |
| Bass FX / Drum FX | Process the bass or drum channel. **CH** means channel. |
| Quick Edit → One Note / One Shot | Edit one note or one drum hit. Select the step first. |
| Edit Tools → Selection | Copy, paste or move a range of steps. |
| Edit Tools → Pattern FX | Paint a hat roll, a bass slide or a cut at individual steps. |
| Produce FX | Only compatible effects appear. Range FX edits steps near the cursor. Pattern FX processes the pattern. Channel FX changes the instrument. |
| Live FX | Use performance controls during playback. |

### Pattern FX

The **DRUM** lane adds a hat roll. **BASS** activates a bass slide. **ALL** cuts all four voices halfway through the marked step. In Song mode the first lane follows the drum pattern. The second and third follow the bass pattern. Check the lane before painting, even when you opened the editor from a pulse.

### Finding tools

- **Create** groups composition, pattern tools, sound design, arrangement, performance, history and options.
- **Playlist** puts Make Unique with copy and paste. Delete is the final row.
- **Songs** starts with slot, save, open and save as. Rename and setup are grouped below the file actions. Live FX and DJ / Link sit together.
- **Settings** groups Auto Preview, Profile and Start Menu first. Guide, Theme and Ghost Notes are next. Link and About are at the end.

## Quick Edit and save protection

Hold **SELECT** on a step. Use **Up / Down**, then **A** to open the highlighted control. Tap **SELECT** again to check shortcuts. **B** returns to the previous panel. Hold **A** on a painted note for its full properties.

| Selection | Quick Edit |
|---|---|
| PU1, PU2 or Bass note | Length / Dup, Velocity, Slide / Speed, Roll and Pitch. Pulse notes also offer per-note sounds and the sound brush. |
| Drum hit in either grid | Roll, Velocity, Pan and Pitch in the same order. Eligible Drum Rack rows also offer Rename first. |
| Empty step | Grid and painting tools depend on the editor. Place a note to see its properties. |

**Settings → Guide → Beginner** adds a short explanation to the shortcut sheet. Open Bass FX, highlight Gate and hold **SELECT** to see how it trims the sample. In Envelope, choose Attack to learn what controls the time to peak. Release SELECT and tap **B** to keep editing the same control.

| Drum Piano | Bass FX | Envelope |
|---|---|---|
| ![Drum properties](previews/guide/quickDrum.png) | ![Gate help](previews/guide/helpGate.png) | ![Attack help](previews/guide/helpAttack.png) |


Hold **SELECT** on a PU1 or PU2 note for Quick Edit. The help row distinguishes changes to one note, a brush for future notes and reuse of a pattern sound. Zoom changes made during playback apply when stopped.

![One note](previews/guide/instrumentQuick0.png) ![Brush](previews/guide/instrumentQuick1.png) ![Used sounds](previews/guide/instrumentQuick2.png)

## Alpha 14.0 · Quick Edit

Hold **SELECT** on a PU1 or PU2 note in Piano Roll. **Note Sound** sets that note, **Paint Sound** sets the brush for new notes and **Used Sounds** picks a sound from the pattern. In Playlist, hold **SELECT** and press **B** for **Song Form**. Time estimates one pass at the internal tempo, including repeats.

![Quick Edit](previews/guide/quickNote0.png) ![Song Form](previews/guide/songForm.png)

## Alpha 13.7.1 · Settings → About

New cartridge artwork and scrolling credits with Pocket Worm. Open **Settings**, press **↑** from the first row and choose **About**. **A** or **B** returns to the same row. **START** controls playback without leaving the credits.

![Title](previews/guide/emulated-start.png) ![Settings](previews/guide/aboutMenu.png) ![Credits](previews/guide/about.png)


[Visual shortcut index](docs/Shortcuts.md)

**Alpha 45.0 · Game Boy and Game Boy Color**

[First beat](#first-beat) · [Piano Roll](#piano-roll) · [Speech](#speech) · [Legacy SMP](#sampler) · [Sound design](#sound-design) · [Modulation table](#modulation-table) · [Arrangement](#arrangement) · [Saving](#saving) · [Coming from LSDj](#coming-from-lsdj) · [Pocket Worm](#pocket-worm)

This guide follows the source build. Check your version if you use the older public mobile ROM. The cut counter and scale bypass for sliced samples first appear in 13.4.

| Start here | Find a window | Read the shortcuts |
|---|---|---|
| ![Welcome](previews/guide/welcome.png) | ![Navigation](previews/guide/toolBar.png) | ![Piano help](previews/guide/morePiano.png) |

**Start** plays or stops. **A** opens or applies. **B** takes you back. Tap **Select** for Windows. In Piano Roll or Drum Rack, hold **Select** for Quick Edit, then press **Select** again for shortcuts. For a combination, hold the first button and tap the second. **Select + B** and **B + Select** can do different things.

## First beat

1. Press **Start → New Song**. Choose your tempo, root and scale in Song Setup. Press **A** to enter the rack.
2. Select **Drums →** to focus the grid and press **A**. Place the kick on steps **01** and **09**. Leave it on Noise to keep WAV free for bass.
3. On **+ Add**, tap **←** for a Noise snare. Place it on **05** and **13**. Return to **+ Add** and tap **→** for a closed Noise hat.
4. Hold **Select** and tap **→** for a Fill 2 preview. Press **A** to apply. The fill skips steps already occupied on the same hardware channel.
5. Press **Start**. Go back with **B**, select Bass and open its grid. Put the root on **01** and **09**. Add a short higher note on **15**. Try a triplet on the last hat.
6. Stop and [save](#saving) before experimenting. Use another slot to keep a second version.

| Voice | Typical use | What shares it |
|---|---|---|
| PU1 | Harmony, chip bass or a swept kick | Bass in PU1 mode takes this voice |
| PU2 | Melody, pluck or percussion | One pulse note at a time |
| WAV | Native bass, 808 or sampled cuts | PCM drums compete with the bass |
| NOI | Snare, hats, shaker, wind | Noise rows compete with each other |

If you see a blocked step, check the engine on both rows. For example, try a Noise kick under a sampled bass. A mixer strip can control a sound even when it shares its hardware voice with other strips.

## Piano Roll

| Velocity | Roll and slide | Slide target |
|---|---|---|
| ![Velocity](previews/guide/directVel.png) | ![Roll and slide](previews/guide/slideRoll.png) | ![Target](previews/guide/slideSelected.png) |

| Goal | Action |
|---|---|
| Write a note | Move with the D-pad and tap **A**. Hold **A** on a note to edit it. |
| Repeat a pitched note | Hold **Select**, tap **B** to cycle ×1 to ×4. ×3 gives three attacks in the first step. ×1 removes the roll. |
| Slide into another pitch | Write two pitches. Select the first note and press **Select + A**. Check the corner marker and listen with **Start**. In Instrument → Slide, **Select + ←/→** changes the shared rate. |
| Change a single drum hit | Hold **A** on the hit. Adjust roll, velocity, pitch or pan. Open Drum Piano for a pitched sequence. |
| Find velocity or pan lanes | Hold **Select** in Drum Piano and open the lanes. Move **← →** between steps, **↑ ↓** to edit and **Select** to advance. |
| Zoom or duplicate | Stop playback. Hold **Select** for Quick Edit. Choose Zoom for 8 or 16 steps. Select an existing note for Duplicate. Leave space after it. |
| Check another melody | Toggle Ghost Notes in Settings. |

[More note controls](README.md#note-lanes) · [Drum Lab and rolls](README.md#drums)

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

### Transport

Press **Select**, highlight **1 Channel Rack** in Windows and press **↑**. Use **A** or **↑** to cycle through tempo, mode and pattern. **← →** changes the highlighted value. **↓** returns to Windows and **B** returns to the editor.

### Add a drum from the library

In the Drum Rack, choose **+ ADD → Sample Library**. Use the D-pad to pick a group and **A** to browse it. Tap **A** on a sample to load it. **B** returns to the group grid and then to Add Drum. The 808s group routes to Bass and Startup previews the startup sound.

### Pitch bands

In Monitor, press **↓** from the stereo scope or **↑** from XY to open **PITCH RTA SIM**. Select one of 12 bands with **← →**. The Hz readout gives the band center. Press **A** to zoom, then **A** to hold or resume the display without stopping playback. **B** restores the compact meters. Press **↑** to return to the scope.

Bars estimate pulse, WAV and tuned 808 activity from note pitch. Other PCM uses short blocks of sample data and NOISE uses a broad approximation based on its clock setting. The compact scale marks 32, 125, 800 and 5000 Hz. Zoom in for separate PCM and NOI meters. This view does not measure the output spectrum or harmonics.

### Stereo scope zoom

| Meters | Full stereo | Full stereo on DMG |
|---|---|---|
| ![Meters](previews/guide/stereo.png) | ![Expanded L and R](previews/guide/scopeFull.png) | ![DMG](previews/guide/scopeFull-dmg.png) |

Open **Select → Monitor**. Switch views with **↑ ↓**. Press **A** in either compact view to expand it. During playback press **A** again to freeze or resume the picture. **← →** chooses MIX, PU1, PU2, WAV or NOI. **B** restores the meters. **Start** controls playback. SIM indicates a modeled trace.

## Speech

| Speech | Voice notes | Pulse sound | Note colors |
|---|---|---|---|
| ![Speech bank](previews/guide/voiceKeys.png) | ![Voice piano](previews/guide/voiceRoll.png) | ![Sound picker](previews/guide/pulseNote0.png) | ![Pulse notes](previews/guide/pulseColors0.png) |

Open **Bass → Wave / ADSR**. Press **↑** from the first control, then **← →** to choose **PCM, WAV, SPEECH or PU1**. From PCM, two taps right select Speech. Press **↓**, browse with **← →** and audition with **A**. In Piano Roll each key triggers a synthesized sound. Write a phrase one note at a time. Speech shares WAV with PCM drums. Use Noise drums to avoid cutting off a syllable.

On PU1 or PU2 hold **A** on a note and go **↑** from Length to **Sound**. Choose with **← →** and audition with **A** while stopped. **AUTO** restores the pattern or channel sound. On Game Boy Color, bass is purple and percussion orange. Save with the matching Studio version to preserve per-note instruments.

[See Speech on a monochrome Game Boy](previews/guide/voiceKeys-dmg.png). Read each row from C through B in semitone order. The map repeats every three octaves.

| Octave | C | C♯ | D | D♯ | E | F | F♯ | G | G♯ | A | A♯ | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | AH | EH | EE | OH | OO | UH | AY | AI | OW | MM | SS | SH |
| 2 | BA | BE | BI | BO | BU | DA | DE | DI | DO | DU | KA | KO |
| 3 | PA | PE | PI | PO | PU | TA | TE | TI | TO | TU | MA | MO |

Try **C2 → F2 → C3 → F3** for **BA DA PA TA**. These are 36 synthesized units stored in the ROM. There is no text entry. Use note length to control articulation.

## Sampler

Legacy songs retain SMP until you change engines. Keep a backup before switching. New projects use Drum Rack for sampled hits and Bass PCM for pitched 808s.

| Play cuts | Choose a sample per note | Reuse that sample |
|---|---|---|
| ![Cut number](previews/guide/cutIndex.png) | ![Sample lock](previews/guide/sampleNote.png) | ![Paint lock](previews/guide/paintLock.png) |

**SMP 04, 08 or 12** divide one recording into equal parts. In the Piano Roll, **C03** means cut 3. The footer shows the cut at the cursor pitch and the total. The header follows the existing note when you move over its sustain. All twelve keys remain available in these modes even with scale guidance enabled. Your song key stays intact.

| Key | C | C♯ | D | D♯ | E | F | F♯ | G | G♯ | A | A♯ | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| SMP 04 | 1 | 2 | 3 | 4 | 1 | 2 | 3 | 4 | 1 | 2 | 3 | 4 |
| SMP 08 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 1 | 2 | 3 | 4 |
| SMP 12 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |

Try **SMP 04** with a short rhythmic sample. Write **C, C♯, D, D♯** on successive steps. Repeat with **C, D, D, C♯**. Listen for the reordered attacks. The next cut interrupts the current one. Trim silence before importing a loop in Studio so the first attack lines up with C.

**SMP MELO** plays pitched samples. Hold **A** on a note, choose **Sample**, pick **01–13** and press **A** to listen while stopped. **Paint Lock** assigns the selected sound to new notes. Switch it off when finished. **AUTO** follows the pattern sound and then the channel default. Choosing AUTO on an existing note clears that note’s override.

## Sound design

| Oscillator | While playing | Per-note colors |
|---|---|---|
| ![Oscillator](previews/guide/designOsc0.png) | ![Live controls](previews/guide/oscLive.png) | ![Samples](previews/guide/sampleColors.png) |

- **Channel** — choose Harmony or Melody in the rack and press **←**. Change Duty to adjust pulse width or Level to balance the sound. Use ENV for the volume contour, MOD for movement and SEQ for repeating changes. The live preview is simplified while playing.
- **Pattern** — select the pattern first. Open Sound Browser, hold **A** and promptly tap **→** for PAT SOUND. **↑ ↓** selects a sound, **A** assigns it and **GLOBAL** restores the channel default. Shared mixer and effect settings still apply.
- **Note** — hold **A** on a step for its individual settings. Try a softer velocity before changing the entire channel volume.
- **Automation** — open Instrument → Automation → Volume Curve. Move **← →** to a step and **↑ ↓** to set its level. **Select** cycles curve shapes. **Start** plays the song or loop. Check the preview before joining points.
- **Noise** — hold **Select** and tap **B** on a Noise row to open Drum Lab. Use **A** to audition, **← →** to edit and **B** to return. Try a short decay on hats.

[Sound controls and examples](README.md#sound-design) · [Arp Table](README.md#loop--arp-table)

## Modulation table

Choose Harmony, Melody or native Bass and open **OSC / ADSR** (Wave / ADSR on Bass). Tap **Select** three times from OSC to reach **SEQ**. Move down to **TABLE A** and press **A**. This view edits the same four steps as SEQ and Arp Table. It is unavailable on PCM, Speech, legacy SMP and Noise.

| PU1 | PU2 | Native WAV |
|---|---|---|
| ![PU1 modulation](previews/guide/modGrid0.png) | ![PU2 modulation](previews/guide/modGrid1.png) | ![WAV modulation](previews/guide/modGrid2.png) |

Read each column from top to bottom. **← →** chooses a step and **↑ ↓** chooses a row. **A** cycles the selected value. **Select** auditions a note while stopped. **Start** plays or stops the sequence. **B** returns to the same step in SEQ.

| Row | What changes |
|---|---|
| Level | 100%, 50%, 25% or silence, relative to the envelope. |
| Pan | BASE follows the mixer. L, R and CTR send the step left, right or to both sides. |
| Duty / Wave | PU1 and PU2 use pulse widths. WAV can return to BASE or switch to sine, saw or square. Step 01 changes the base oscillator. Pulse widths use the oscillator’s 1/8, 1/4, 1/2 and 3/4 labels. Widths on steps 02–04 are relative to that base. |
| Pitch | Step 01 is the root. Steps 02–04 cycle through the chord’s four offsets in semitones. Editing an offset with the table off starts a minor table. |
| Motion | Enables the level, pan and oscillator rows. The chord has its own switch. |
| Time | Values ending in S are fractions of a second. The other rates follow transport during playback. |
| Chord | Off, Minor, Major, Sus 4 or Open 7. MOD ARP indicates an existing simple arpeggio. Choosing a table replaces it. |

**Try a stereo minor chord.** On a fresh pulse patch, choose Minor in the Chord row. Check for **+00, +03, +07, +12**. Set step 02 to L, step 04 to R and soften step 03 to 50%. Choose 1/16, then play a sustained note. Switch Motion off to hear the pitch pattern alone. Switch Chord off for a single pitch. Save the song to keep the result.

The settings belong to the instrument across patterns. Slides take priority over arpeggios. A PCM hit can borrow WAV and interrupt its modulation. Existing presets and songs reuse their original storage. [See the monochrome screen](previews/guide/modGrid1-dmg.png).

## Arrangement

Open **Select → Playlist**. Each row is a track. Columns represent positions in the song. Choose a pattern with **B + ←/→**, paint with **A**, clear with **B + A** and open the selected clip with **B + Start**. Hold **A** for clip options. **B + ↑/↓** adjusts song length.

Try four positions. Start with drums alone, add bass in position 2, add the melody in 3 and remove the kick for a break in 4. Use **Make Unique** before changing a repeated clip if the original should stay unchanged. Choose **Song** to hear the arrangement instead of repeating the current pattern.

In **Mixer**, use **← →** to choose a strip and tap **A** to cycle to **Submix**. Choose a row with **↑ ↓**, change level with **← →**, mute with **A** and pan with **Select + ←/→** in the channel list. Check the [mixer views](README.md#mixer) and [performance controls](README.md#performance) before playing live.

## Saving

**RC38–RC43 share the compressed song pool.** Use RC40 or newer for pinned clips. Saving a song writes both banks together. Twenty directory slots share 240 sectors of 256 bytes. Large songs can exhaust the pool before slot 20. A replacement needs room for a new copy. If **SONG MEMORY FULL** appears, keep the project open. Back up the battery save before freeing space. Changing slot alone cannot create space. Extended undo history is disabled in this format.

A populated v9 save opens in legacy mode. To import a supported 128 KiB v9 save, back it up and run the following command from the repository root with Python 3. Use a fresh destination filename.

```sh
python tools/convert38.py original.sav Pocket-DAW-RC43.sav
```

Pair the new file with Pocket-DAW-RC43.gb. Do not run this converter on an RC38 compressed save. Copy that save directly under the new ROM name. Keep the original with its matching ROM. Studio builds before RC41 cannot edit compressed saves safely.

### Studio on Windows

In Song Memory, open a compressed save. Select a slot and use **SAVE .PD16** to export both banks. **IMPORT SONG** accepts a .pd16 file in compressed mode. **MOVE UP / MOVE DOWN** reorder complete projects. Save the edited archive as a new file. The sample library stays in the ROM. MIDI, FLP and LSDj converters still require legacy projects.

1. Open **Select → Songs**. Choose a free slot and **Save Song**. Confirm an overwrite only if you intend to replace that slot. Save again after renaming.
2. Keep the **.gb** and **.sav** together under the same base name. The ROM contains the samples. The battery save holds patterns, arrangement and settings. A save state is a different file.
3. On mobile, import the battery save in your emulator. Export any existing save first. Back up the pair before changing samples, emulator or cartridge.
4. Wait for save confirmation before switching off. Check the memory warning above if a write fails.
5. For legacy v9 files only, work on a copy in Windows Studio. Export individual projects as **.pdaw** and keep their matching ROM. [Song and slot reference](README.md#song-files)

## Coming from LSDj

| If you used… | Start here | Difference to listen for |
|---|---|---|
| Phrase and chain screens | Piano Roll and Playlist | Clips reuse patterns. Check shared references before editing. |
| Instrument and command columns | Hold **A** on a note, then try the lanes | Pitch, velocity and pan have separate visual controls. |
| Instrument tables | [Modulation table](#modulation-table), MOD and Automation | These editors cover specific parameters. They do not execute arbitrary LSDj table commands. |
| KIT instruments | Drum Rack | Drum Rack places individual hits. |

For a fast chip arpeggio, start with a sustained pulse note. In Arp Table try **+00, +03, +07, +12**. Tune the speed while the loop plays. Use PU2 for a separate answer.

## Pocket Worm

Enter **↑ ↑ ↓ ↓ ← → ← →** from the title. **A** pauses or retries, **Start** controls the music and **B** returns to the DAW. Eat 11 fruits on a map to unlock the next. Press **↑** while paused for the local top five. [Maps, borders and scores](README.md#pocket-worm)

[All screens](Gallery.md) · [Detailed reference](README.md#screen-reference) · [Guía en español](ES.md)
