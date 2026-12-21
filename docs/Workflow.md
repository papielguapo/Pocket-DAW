# Pocket DAW workflow

From a channel name in Channel Rack, press **Left** to edit the current sound, or **Right** to move into the step grid. On Drums, Left opens the engine for the last selected lane. **B** returns to the rack.

Press **A** on a channel name to open Instrument. These shortcuts use the right arrow on that menu.

| Row | Right | What changes |
| --- | --- | --- |
| OSC / ADSR, Wave / ADSR Engine/Edit or Drum Engine (row 3) | LFO | A synth setting or a 16-step lane |
| Beat FX, Bass FX or Drum FX (row 4) | Produce FX | A stamp on the selected pattern or instrument |
| Automation | Curve | Pattern volume for the selected track. Drums share one volume lane. |

Press **Select** to see a short description of the highlighted window. Use **B** to return.

![Window descriptions](../previews/guide/windows11.png)

Left jumps to the next page of actions. On the first row, Right opens the sound browser or starts a new drum lane. A opens the piano roll or the last active drum row.

![Piano or sounds](../previews/guide/polishHome.png) ![Drum controls](../previews/guide/polishKit.png) ![Automation shortcut](../previews/guide/polishInstrument.png)

## Returning to an edit

**Select + A** on a channel name reopens that voice’s last piano position. You can also use **A → Piano Roll**. Harmony, Melody and Bass remember their own step and keyboard range within the song. Pressing A in the grid opens the exact step you chose.

In the sound browser, hold **A** to save or clear a favorite for the group. Press **A + Up** to recall it without loading it. **A + Start** auditions the highlighted sound while stopped. **B** leaves the browser. The waveform stays clear during playback in the oscillator editor.

![Favorite recalled](../previews/guide/favoriteRecall.png) ![Drum engines](../previews/guide/drumsTagged.png)

## Notes and hits

In Piano Roll, hold B and press Select. Choose **Select + Copy**, extend the range with Left/Right and press Up. **Select+A** pastes and advances by the range length while another copy fits. Repeat to fill the bar. Occupied steps block chained paste, including steps under rests. B cancels the pending preview and keeps earlier copies. A pastes once and exits.

Hold A anywhere on a pitched note. On **Length**, tap A to duplicate the complete note directly after it. The copy keeps the pitch, length, velocity, repeats, slide and per-note PCM effects. **LIMIT** means the copy would touch another note, a conflicting WAV hit or the next bar. On **Pitch**, tap A to audition. With Auto Preview enabled, Left and Right also play the new pitch while stopped.

While stopped in Piano Roll, hold B and tap Select, then tap Left or Right to switch between 8 and 16 steps. The 8-step view follows the cursor across step 09. Playback and range selection use all 16 steps.

On Slide, tap A to toggle, or choose Left for off and Right for on. With Slide enabled, Right cycles the song-wide slide rate through FAST, SLOW and NORM. This affects all slides, including existing notes. Select opens the slide lane. On Roll ×, use A or Left/Right for one to four hits. A triplet shows TRI. B from this panel returns to the original step.

![Duplicate a note](../previews/guide/copyReady.png) ![Bass slide](../previews/guide/polishSlide2.png) ![Pulse triplet](../previews/guide/polishRoll0.png)

Hold A on a drum step. The editor starts on Roll ×. Choose Pitch, Velocity or Pan and tap A for the corresponding lane. Up/Down edits one hit. Left/Right chooses the step. B returns to the hit panel. The instrument's Automation lane controls the whole kit.

![Drum step](../previews/guide/polishHit.png) ![Velocity](../previews/guide/polishVelocity.png) ![Pan](../previews/guide/polishPan.png)

## Playlist

**LINK** marks patterns used more than once in the same track. A chain appears on the other instances. Editing the pattern changes each linked clip. **UNIQ** means only one active bar in that track uses it. The miniature underneath a melody shows its note lengths. Drum miniatures separate high hits, backbeats and low hits. During playback the bar readout shows the section and repeat count. **B + Start** opens the visible clip. Press **B** to return to the Playlist.

Hold Select and tap Right to append all four tracks from the selected column. The section label and repeat count travel with the clips. The new column shares its patterns with the source. Select + A duplicates just one clip into an independent pattern. B+UP:SHOW protects a hidden bar after shortening a song. Hold B and press Up to reveal that bar.

![Linked bars in Playlist](../previews/guide/polishAppend.png)

## Comparing effects

![Original](../previews/guide/dry.png) ![With effect](../previews/guide/wet.png)

Choose a stamp with Up/Down and its amount with Left/Right. **Select** starts the current pattern with the effect. Press Select again for the original. Each switch restarts playback. Changing the amount or stamp discards the preview. **A** commits the stamp once, **B** discards the uncommitted preview. Exiting a preview resumes the previous transport mode from the beginning. Keep the song stopped when comparing if the playback restart is unwanted.

## PCM editing

Open **Bass FX** or **Drum FX** for a PCM sound. **Sample Start** moves the left edge. **Gate** sets the right edge at 100%, 50% or 25% of the original sample. Press **Left** to shorten it and **Right** to lengthen it. **Reverse** reads the sample from the opposite end. The bright span shows what plays.

With playback stopped, tap **A** to audition the whole span. Auto Preview also plays the result when you change Gate. In a pattern a shorter note or another hit can stop playback before the end marker.

For an individual PCM note, hold A on the note and scroll to Reverse or Drive. FLIP reverses the channel setting for that step. BASE follows the channel.

![Sample window](../previews/guide/trimFx2.png) ![Step override](../previews/guide/reverseNote3.png)

## LFO

![LFO destination and depth](../previews/guide/modLFO.png)

Use Up/Down for the row and Left/Right for the value. Press A to apply. Start controls playback.

- Pitch and duty use the native synth modulation with a shared rate. Duty applies to pulse voices. Pitch is unavailable for PCM bass.
- Volume writes the current pattern's 16 volume steps. Pan writes the selected drum lane's pan steps. Depth and shape determine the values. Rate is cycles per pattern. Applying replaces the corresponding lane, keeping other packed parameters intact.

## Volume curve

On **Harmony**, **Melody** or **Bass** in the Channel Rack, press **A**, **Left**, **Down**, **Right**, one at a time. On **Drums**, use **A**, **Left**, **Right**. In the Instrument list, press **A** on Automation for Volume Curve, Step Editor, LFO and Reset. **Right** opens the curve directly. **Select+A** jumps to the step editor. Reset clears volume automation for the current channel and pattern after confirmation. **B** cancels.

![Automation menu](../previews/guide/auto11.png)

With Auto Preview on, move up or down in the Piano Roll while stopped to audition pitches. Press A to write a note. On an empty step the header gives the pitch and octave under the cursor.

![Pitch before writing](../previews/guide/pitch11.png)

![Curve preview](../previews/guide/curvePreview.png) ![Points](../previews/guide/modCurve.png) ![Shortcuts](../previews/guide/polishHelp.png)

Move with Left/Right, then edit the volume directly with Up/Down. Press A to pin a point. Move to the second point and adjust it. Select cycles Linear, Ease In and Ease Out. The line previews the intermediate values before you commit. A joins the points. B cancels the proposed line or exits. Endpoint edits are immediate. The pattern stores the resulting values.

## Undo and redo

![Undo or redo from the rack](../previews/guide/polishHistory.png)

From the channel rack, piano roll, drum rack or playlist, hold Select for help and press Left to undo or Right to redo. Repeat for each change. The latest snapshot has dedicated space. Up to ten additional snapshots share unused upper save slots across both directions. Saving songs has priority. Starting a new edit clears the redo branch. History is session-only. Back up your SAV before changing ROM versions.

## Envelope editor

Open the oscillator editor on Harmony, Melody or Bass. Press Select to reach ENV. Up/Down picks a stage. Left/Right adjusts its value from 00 to 15 and enables ADSR. The top row toggles the envelope without losing its settings. Press A while stopped to audition. B returns to OSC. The highlighted segment shows the selected stage. Sustain is a level and the hold width is illustrative.

In **Bass FX** for an 808 PCM instrument, scroll past Crossfade to ADSR, Fade In and Fade Out. These controls share Attack and Release with ENV. Adjusting either enables ADSR. Fade Out starts at note release and cannot extend the sample past its end or gate. Press A while stopped to audition.

In Drum FX on PCM lanes, scroll below Pan for Fade In and Fade Out. Each switch applies stepped attenuation to the first or last quarter of the trimmed sample. The line above the waveform marks the active range between Sample Start and Gate.
