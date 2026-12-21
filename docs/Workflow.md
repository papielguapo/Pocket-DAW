# Pocket DAW workflow

From a channel name in Channel Rack, press **Left** to edit the current sound, or **Right** to move into the step grid. On Drums, Left opens the engine for the last selected lane. **B** returns to the rack.

Press **A** on a channel name to open Instrument. These shortcuts use the right arrow on that menu.

| Row | Right | What changes |
| --- | --- | --- |
| OSC / ADSR, Wave / ADSR Engine/Edit or Drum Engine (row 3) | LFO | A synth setting or a 16-step lane |
| Beat FX, Bass FX or Drum FX (row 4) | Produce FX | A stamp on the selected pattern or instrument |
| Automation | Curve | Pattern volume for the selected track. Drums share one volume lane. |

Left jumps to the next page of actions. On the first row, Right opens the sound browser or starts a new drum lane. A opens the piano roll or the last active drum row.

![Piano or sounds](../previews/guide/polishHome.png) ![Drum controls](../previews/guide/polishKit.png) ![Automation shortcut](../previews/guide/polishInstrument.png)

## Notes and hits

Hold A anywhere on a pitched note. On Slide, tap A to toggle, or choose Left for off and Right for on. Select opens the slide lane. On Roll ×, use A or Left/Right for one to four hits. A triplet shows TRI. B from this panel returns to the original step.

![Bass slide](../previews/guide/polishSlide2.png) ![Pulse triplet](../previews/guide/polishRoll0.png)

Hold A on a drum step. The editor starts on Roll ×. Choose Pitch, Velocity or Pan and tap A for the corresponding lane. Up/Down edits one hit. Left/Right chooses the step. B returns to the hit panel. The instrument's Automation lane controls the whole kit.

![Drum step](../previews/guide/polishHit.png) ![Velocity](../previews/guide/polishVelocity.png) ![Pan](../previews/guide/polishPan.png)

## Playlist

Hold Select and tap Right to append all four tracks from the selected column. The section label and repeat count travel with the clips. The new column shares its patterns with the source. Select + A duplicates just one clip into an independent pattern. B+UP:SHOW protects a hidden bar after shortening a song. Hold B and press Up to reveal that bar.

![Linked bars in Playlist](../previews/guide/polishAppend.png)

## Comparing effects

![Original](../previews/guide/dry.png) ![With effect](../previews/guide/wet.png)

Choose a stamp with Up/Down and its amount with Left/Right. **Select** starts the current pattern with the effect. Press Select again for the original. Each switch restarts playback. Changing the amount or stamp discards the preview. **A** commits the stamp once, **B** discards the uncommitted preview. Exiting a preview resumes the previous transport mode from the beginning. Keep the song stopped when comparing if the playback restart is unwanted.

## PCM editing

Open Bass FX or Drum FX for sample start, gate and reverse. For an individual PCM note, hold A on the note and scroll to Reverse or Drive. FLIP reverses the channel setting for that step. BASE follows the channel.

![Sample window](../previews/guide/trimFx2.png) ![Step override](../previews/guide/reverseNote3.png)

## LFO

![LFO destination and depth](../previews/guide/modLFO.png)

Use Up/Down for the row and Left/Right for the value. Press A to apply. Start controls playback.

- Pitch and duty use the native synth modulation with a shared rate. Duty applies to pulse voices. Pitch is unavailable for PCM bass.
- Volume writes the current pattern's 16 volume steps. Pan writes the selected drum lane's pan steps. Depth and shape determine the values. Rate is cycles per pattern. Applying replaces the corresponding lane, keeping other packed parameters intact.

## Volume curve

![Points](../previews/guide/modCurve.png) ![Shortcuts](../previews/guide/polishHelp.png)

Move with Left/Right, then edit the volume directly with Up/Down. Press A to pin a point. Move to the second point and adjust it. Select cycles Linear, Ease In and Ease Out. A joins the points. B unpins or exits. Endpoint edits are immediate. The pattern stores the resulting values.

## Undo and redo

![Undo or redo from the rack](../previews/guide/polishHistory.png)

From the channel rack, piano roll, drum rack or playlist, hold Select for help and press Left to undo or Right to redo. Repeat for each change. The latest snapshot has dedicated space. Up to ten additional snapshots share unused upper save slots across both directions. Saving songs has priority. Starting a new edit clears the redo branch. History is session-only. Back up your SAV before changing ROM versions.
