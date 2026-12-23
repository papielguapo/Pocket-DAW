# Pocket DAW | Screen gallery

## RC12 · Sound editing

| Noise in Drum Rack | Synth in Instrument |
| --- | --- |
| ![Quick Edit on a Noise row](previews/guide/rowQuick.png) | ![Instrument on a pulse](previews/guide/synthNameEntry.png) |
| ![Drum row label](previews/guide/nameNoise.png) | ![Channel label](previews/guide/nameSynth.png) |

| Channel | Stopped | Playing |
| --- | --- | --- |
| PU1 | ![PU1 stopped](previews/guide/scopeIdle0.png) | ![PU1 playing](previews/guide/scopePlaying0.png) |
| PU2 | ![PU2 stopped](previews/guide/scopeIdle1.png) | ![PU2 playing](previews/guide/scopePlaying1.png) |
| 808 PCM | ![808 PCM stopped](previews/guide/scopeIdle2.png) | ![808 PCM playing](previews/guide/scopePlaying2.png) |
| Bass WAV | ![Bass WAV stopped](previews/guide/scopeIdle4.png) | ![Bass WAV playing](previews/guide/scopePlaying4.png) |

## Alpha 14.0 · Quick Edit

Hold **SELECT** on a PU1 or PU2 note in Piano Roll. **Note Sound** sets that note, **Paint Sound** sets the brush for new notes and **Used Sounds** picks a sound from the pattern. In Playlist, hold **SELECT** and press **B** for **Song Form**. Time estimates one pass at the internal tempo, including repeats.

![Quick Edit](previews/guide/quickNote0.png) ![Song Form](previews/guide/songForm.png)

## Alpha 13.7.1 · Settings → About

New cartridge artwork and scrolling credits with Pocket Worm. Open **Settings**, press **↑** from the first row and choose **About**. **A** or **B** returns to the same row. **START** controls playback without leaving the credits.

![Title](previews/guide/emulated-start.png) ![Settings](previews/guide/aboutMenu.png) ![Credits](previews/guide/about.png)


[Visual shortcut index](docs/Shortcuts.md)

[English controls and walkthrough](README.md) | [Workflow](docs/Workflow.md)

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

## Alpha 13.6 · Speech and per-note presets

| Speech | Monochrome | Sequence | Pulse instrument |
|---|---|---|---|
| ![Speech](previews/guide/voiceKeys.png) | ![DMG](previews/guide/voiceKeys-dmg.png) | ![Piano Roll](previews/guide/voiceRoll.png) | ![Sound](previews/guide/pulseNote0.png) |

[Play a phrase and edit individual notes](MANUAL.md#speech).

## Legacy SMP saves and Pocket Worm

| Engine | Sample | Brush | Slots |
|---|---|---|---|
| ![Engine](previews/guide/smpMelo.png) | ![Sample](previews/guide/sampleNote.png) | ![Brush](previews/guide/paintLock.png) | ![Slots](previews/guide/sampleColors.png) |

### Maps and local scores

| 1 · Lines | 2 · Gates | 3 · Beats |
|---|---|---|
| ![Lines](previews/guide/wormMap1.png) | ![Gates](previews/guide/wormMap2.png) | ![Beats](previews/guide/wormMap3.png) |
| 4 · Cross | 5 · Maze | Maze on DMG |
| ![Cross](previews/guide/wormMap4.png) | ![Maze](previews/guide/wormMap5.png) | ![Monochrome](previews/guide/wormMap5-dmg.png) |

Pocket Worm starts in **Classic**, an endless score run. **A** pauses and **→** selects Lines, the first challenge. From Classic, **←** jumps to your highest unlocked map. Press **A** to play. Changing maps starts a fresh run.

Eat **11 fruits on each map** to unlock the next one. After a short celebration the next map starts automatically. Press **A** to skip the wait or **↑** to open the leaderboard and hold the transition. Clear Maze to finish. You can replay any unlocked board with **← →** while paused. Progress comes from the saved high scores. Classic and automatic play are separate.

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
- Finishing a manual run with at least one fruit records a qualifying score automatically. More fruit wins. Fewer moves breaks ties. Automatic play earns no scores. The earlier Classic record appears as **LEGACY**.
- Open **Top 5** during a pause to set your name in advance. You can also sign a new score before the next map starts, retrying or leaving. Press **A**, choose each character with **↑ ↓**, move with **← →**, then press **A** to save or **B** to cancel. Use up to 12 letters, numbers, spaces or hyphens. **PLAYER** is the default. Your chosen name is reused until you leave Pocket Worm.
- All six boards share 384 bytes of the local .sav. They stay with the save when you move individual songs in Studio.

## Alpha 13.1 · Pulse drums and Sampler

| | | |
|---|---|---|
|![Kick and snare](previews/guide/pulseDrums.png)<br>Kick and snare|![KIK and SNR](previews/guide/pulsePlaylist.png)<br>KIK and SNR|![Pulse percussion](previews/guide/pulseKit0.png)<br>Pulse percussion|
|![808](previews/guide/pat808.png)<br>808|![Reese](previews/guide/patReese.png)<br>Reese|![Rack](previews/guide/patBand.png)<br>Rack|
|![Pulse bass choices](previews/guide/bassPair0.png)<br>Pulse bass choices|![Two pulse basses](previews/guide/pulseBassRack.png)<br>Two pulse basses|![Eight slices](previews/guide/chops8.png)<br>Eight slices|
|![Sampler](previews/guide/samplerRack.png)<br>Sampler|![SMP](previews/guide/samplerPlaylist.png)<br>SMP|![Crackle](previews/guide/vinylNoise.png)<br>Crackle|
|![Wind](previews/guide/windNoise.png)<br>Wind|![Off](previews/guide/airOff.png)<br>Off|![Strum](previews/guide/strum126.png)<br>Strum|
|![Section](previews/guide/part126.png)<br>Section|![Monitor](previews/guide/master126.png)<br>Monitor||

## Playlist & Mixer

| | | |
|---|---|---|
|![clipSource](previews/guide/clipSource.png)<br>clipSource|![clipBlank](previews/guide/clipBlank.png)<br>clipBlank|![panReadout](previews/guide/panReadout.png)<br>panReadout|
|![muteReadout](previews/guide/muteReadout.png)<br>muteReadout|![soloReadout](previews/guide/soloReadout.png)<br>soloReadout||

## Quick Rack

| | | |
|---|---|---|
|![Channel](previews/guide/rackQuick0.png)<br>Channel|![Grid](previews/guide/rackGrid0.png)<br>Grid|![Kick](previews/guide/quickKick.png)<br>Kick|
|![Add](previews/guide/quickAdd.png)<br>Add|||

## Loop & Arp Table

| | | |
|---|---|---|
|![Slide](previews/guide/hearSlide.png)<br>Slide|![ARP](previews/guide/arpEditor0.png)<br>ARP|![Pocket Worm](previews/guide/wormCream.png)<br>Pocket Worm|

## Piano Roll

| | | |
|---|---|---|
|![Instrument](previews/guide/instrumentSlide2.png)<br>Instrument|![Slide](previews/guide/slideFromMenu2.png)<br>Slide|![X3](previews/guide/rollBrushEmpty.png)<br>X3|
|![Roll](previews/guide/rollPaint.png)<br>Roll|![Controls](previews/guide/quickNote0.png)<br>Controls||

## Sound Lab and melodic slides

| | | |
|---|---|---|
|![Sound Lab](previews/guide/soundLab.png)<br>Sound Lab|![WAV](previews/guide/labHelp2.png)<br>WAV|![PCM](previews/guide/labHelp2PCM.png)<br>PCM|
|![PU1](previews/guide/nativeSlide0.png)<br>PU1|![PU2](previews/guide/nativeSlide1.png)<br>PU2|![Bass WAV](previews/guide/nativeSlide2.png)<br>Bass WAV|

## Reading the controls

| | | |
|---|---|---|
|![Direction labels in Settings shortcuts](previews/guide/moreSettings.png)<br>Direction labels in Settings shortcuts|![More](previews/guide/windowsMore.png)<br>More|![Shortcuts](previews/guide/moreDrums.png)<br>Shortcuts|
|![Guide](previews/guide/guideBasic.png)<br>Guide|![Bass](previews/guide/helpBass.png)<br>Bass|![Drums](previews/guide/helpSnare.png)<br>Drums|
|![New Copy](previews/guide/pasteNew.png)<br>New Copy|![Rack keys](previews/guide/rackHelp.png)<br>Rack keys|![Roll keys](previews/guide/morePiano.png)<br>Roll keys|
|![Playlist keys](previews/guide/helpPlaylist.png)<br>Playlist keys|![Wave keys](previews/guide/designOsc0.png)<br>Wave keys|![Plugg help](previews/guide/createMenu.png)<br>Plugg help|
|![FX help](previews/guide/designFx0.png)<br>FX help|||

## From a Plugg Trap beat to a song

| | | |
|---|---|---|
|![Plugg](previews/guide/pluggLab.png)<br>Plugg|![ADSR](previews/guide/graphAdsr.png)<br>ADSR|![Guide](previews/guide/quickGuide.png)<br>Guide|
|![Sections](previews/guide/songForm.png)<br>Sections|![64 bars](previews/guide/song64.png)<br>64 bars|![Live](previews/guide/liveSet.png)<br>Live|
|![EMULATED START](previews/guide/emulated-start.png)<br>EMULATED START|![RACK](previews/guide/rack.png)<br>RACK|![STRIP](previews/guide/strip.png)<br>STRIP|

## First beat

| | | |
|---|---|---|
|![Fill preview](previews/guide/fastFill.png)<br>Fill preview|![Saved songs](previews/guide/namedSlots.png)<br>Saved songs|![Four-bar arrangement](previews/guide/arrangement.png)<br>Four-bar arrangement|

## Navigation

| | | |
|---|---|---|
|![WELCOME](previews/guide/welcome.png)<br>WELCOME|![TOOL BAR](previews/guide/toolBar.png)<br>TOOL BAR|![TEMPO BAR](previews/guide/tempoBar.png)<br>TEMPO BAR|
|![INSTRUMENT](previews/guide/instrument.png)<br>INSTRUMENT|![WINDOWS](previews/guide/windows.png)<br>WINDOWS|![PATTERN HITS](previews/guide/drumsTagged.png)<br>PATTERN HITS|

## Song files

| | | |
|---|---|---|
|![SONGS MENU](previews/guide/projectMenu.png)<br>SONGS MENU|![SONG NAME](previews/guide/songName.png)<br>SONG NAME|![CONFIRM SAVE](previews/guide/confirmSave.png)<br>CONFIRM SAVE|
|![New song](previews/guide/newSetup.png)<br>New song|![Guide on](previews/guide/guideOn.png)<br>Guide on|![Guide off](previews/guide/guideOff.png)<br>Guide off|
|![Template slots](previews/guide/personalTemplates.png)<br>Template slots|![Confirm save](previews/guide/saveTemplate.png)<br>Confirm save|![Confirm deletion](previews/guide/deleteTemplate.png)<br>Confirm deletion|
|![TEMPLATES](previews/guide/templates.png)<br>TEMPLATES|![AMEN PICK](previews/guide/amenPick.png)<br>AMEN PICK|![TECHNO PICK](previews/guide/technoPick.png)<br>TECHNO PICK|
|![Songs on Game Boy Color](previews/guide/mySongs.png)<br>Songs on Game Boy Color|![Empty save](previews/guide/emptySongs.png)<br>Empty save|![Setup](previews/guide/savedSetup.png)<br>Setup|
|![Lavanda RKT](previews/guide/lavandaPick.png)<br>Lavanda RKT|![Bongologie](previews/guide/bongoPick.png)<br>Bongologie|![Guess](previews/guide/keyGuess.png)<br>Guess|
|![Last step](previews/guide/rack16.png)<br>Last step|![Next pattern](previews/guide/rackNext.png)<br>Next pattern||

## Drums

| | | |
|---|---|---|
|![Fixed kick](previews/guide/fixedKick.png)<br>Fixed kick|![Noise kick](previews/guide/kickNoise.png)<br>Noise kick|![WAV kick](previews/guide/kickWav.png)<br>WAV kick|
|![Noise editor](previews/guide/noiseDesign.png)<br>Noise editor|![Drum Lab](previews/guide/drumLab.png)<br>Drum Lab|![Roll brush](previews/guide/hatPaint.png)<br>Roll brush|
|![EMPTY RACK](previews/guide/emptyRack.png)<br>EMPTY RACK|![PICK KIT](previews/guide/pickKit.png)<br>PICK KIT|![CUSTOM RACK](previews/guide/customRack.png)<br>CUSTOM RACK|
|![DRUM MANAGE](previews/guide/drumManage.png)<br>DRUM MANAGE|![STEP ROLL](previews/guide/stepRoll.png)<br>STEP ROLL|![RESUME](previews/guide/resume.png)<br>RESUME|
|![Add](previews/guide/addEngine.png)<br>Add|![Row](previews/guide/rowMenu.png)<br>Row|![Noise label](previews/guide/nameNoise.png)<br>Rename a Noise row|
|![Delete a drum row](previews/guide/deleteChannel.png)<br>Delete a drum row|![Drum rack](previews/guide/drums.png)<br>Drum rack|![Custom order](previews/guide/drumOrder.png)<br>Custom order|
|![Noise rack](previews/guide/simpleNoise.png)<br>Noise rack|![Roll counts in the drum Piano Roll](previews/guide/rollGrid.png)<br>Roll counts in the drum Piano Roll||

## Note lanes

| | | |
|---|---|---|
|![Drum rack in monochrome](previews/guide/drums-dmg.png)<br>Drum rack in monochrome|![Drum velocity](previews/guide/directVel.png)<br>Drum velocity|![Slide in the piano roll](previews/guide/slideRoll.png)<br>Slide in the piano roll|
|![Selected slide](previews/guide/slideSelected.png)<br>Selected slide|![Short sample on a long note](previews/guide/sampleEnd.png)<br>Short sample on a long note|![LANE VELOCITY](previews/guide/laneVelocity.png)<br>LANE VELOCITY|
|![LANE PAN](previews/guide/lanePan.png)<br>LANE PAN|![LANE3](previews/guide/lane3.png)<br>LANE3|![LANE4](previews/guide/lane4.png)<br>LANE4|
|![LANE5](previews/guide/lane5.png)<br>LANE5|![QUICK FILL](previews/guide/quickFill.png)<br>QUICK FILL|![Drum piano roll](previews/guide/percpiano.png)<br>Drum piano roll|
|![Triplet](previews/guide/triplet.png)<br>Triplet|![Per-hit pan](previews/guide/notePan.png)<br>Per-hit pan||

## Piano roll

| | | |
|---|---|---|
|![808 with a roll and slide](previews/guide/melRoll23.png)<br>808 with a roll and slide|![The same 808 in DMG mode](previews/guide/melRoll23-dmg.png)<br>The same 808 in DMG mode|![Live recording](previews/guide/recordTake.png)<br>Live recording|
|![MIDI recording](previews/guide/midiTake.png)<br>MIDI recording|![Harmony](previews/guide/melRoll00.png)<br>Harmony|![Bass](previews/guide/melRoll20.png)<br>Bass|
|![PIANO](previews/guide/piano.png)<br>PIANO|![MELODY](previews/guide/melody.png)<br>MELODY|![PROPERTIES](previews/guide/properties.png)<br>PROPERTIES|
|![Selection](previews/guide/selection.png)<br>Selection|![Automation](previews/guide/autoRamp.png)<br>Automation|![PAT BARS](previews/guide/patBars.png)<br>PAT BARS|
|![LONG](previews/guide/long.png)<br>LONG|![BEAT FX](previews/guide/beatFx.png)<br>BEAT FX|![Four bars](previews/guide/chainFour.png)<br>Four bars|
|![PASTE](previews/guide/paste.png)<br>PASTE|![EDIT TOOLS](previews/guide/editTools.png)<br>EDIT TOOLS|![GROOVE](previews/guide/groove.png)<br>GROOVE|
|![TRANSPOSE](previews/guide/transpose.png)<br>TRANSPOSE|![DEGREES](previews/guide/degrees.png)<br>DEGREES||

## Sound design

| | | |
|---|---|---|
|![Pulse presets](previews/guide/pulsePad.png)<br>Pulse presets|![BROWSER](previews/guide/browser.png)<br>BROWSER|![BASS808](previews/guide/bass808.png)<br>BASS808|
|![BASSWAV](previews/guide/basswav.png)<br>BASSWAV|![Library](previews/guide/sampleLibrary.png)<br>Library|![FX](previews/guide/fxGroup.png)<br>FX|
|![Vocals](previews/guide/vocals.png)<br>Vocals|![808](previews/guide/edit808.png)<br>808|![ADSR](previews/guide/env808.png)<br>ADSR|
|![Bass WAV](previews/guide/editBassWav.png)<br>Bass WAV|![Sine](previews/guide/bassSine.png)<br>Sine|![Pulse](previews/guide/pulseDuty.png)<br>Pulse|
|![Lock](previews/guide/harmonyLock.png)<br>Lock|![PCM](previews/guide/sampleEngine.png)<br>PCM|![WAV](previews/guide/nativeEngine.png)<br>WAV|
|![Overlapping bass](previews/guide/bassOverKick.png)<br>Overlapping bass|![OSC](previews/guide/osc.png)<br>OSC|![MOD NEW](previews/guide/modNew.png)<br>MOD NEW|
|![MOD SAVE](previews/guide/modSave.png)<br>MOD SAVE|![Envelope graph](previews/guide/designEnv0.png)<br>Envelope graph|![Tone and modulation](previews/guide/designMod0.png)<br>Tone and modulation|
|![Pulse width](previews/guide/designSeq0.png)<br>Pulse width|![Wave selection](previews/guide/designSeq2.png)<br>Wave selection|![Acid](previews/guide/preset1.png)<br>Acid|
|![Plugg](previews/guide/preset0.png)<br>Plugg|![Trap](previews/guide/preset10.png)<br>Trap|![PULSE LAB](previews/guide/pulseLab.png)<br>PULSE LAB|
|![PULSE TUNE](previews/guide/pulseTune.png)<br>PULSE TUNE|![SIMPLE DRAW](previews/guide/simpleDraw.png)<br>SIMPLE DRAW|![Choose TBL](previews/guide/arpMenu0.png)<br>Choose TBL|
|![Bass voicing](previews/guide/arpCustom2.png)<br>Bass voicing|![Arpeggio editor in monochrome](previews/guide/arpCustom0-dmg.png)<br>Arpeggio editor in monochrome|![WAVE SINE](previews/guide/waveSine.png)<br>WAVE SINE|
|![WAVE TRI](previews/guide/waveTri.png)<br>WAVE TRI|![WAVE EDIT](previews/guide/waveEdit.png)<br>WAVE EDIT|![Envelope release](previews/guide/simpleRelease.png)<br>Envelope release|
|![Sample settings](previews/guide/scopeSample.png)<br>Sample settings|![Scale guide](previews/guide/scale20.png)<br>Scale guide||

## Playlist

| | | |
|---|---|---|
|![Bar assignments](previews/guide/threeBars.png)<br>Bar assignments|![Linked clips](previews/guide/threePlaylist.png)<br>Linked clips|![Track colors](previews/guide/colorDrums.png)<br>Track colors|
|![PLAYLIST](previews/guide/playlist.png)<br>PLAYLIST|![CLIPS](previews/guide/clips.png)<br>CLIPS|![UNIQUE](previews/guide/unique.png)<br>UNIQUE|
|![808 slide](previews/guide/slideDetail.png)<br>808 slide|![Fill every two steps](previews/guide/lane6.png)<br>Fill every two steps|![Alternate pan](previews/guide/lane9.png)<br>Alternate pan|

## Mixer

| | | |
|---|---|---|
|![SUBMIX](previews/guide/submix.png)<br>SUBMIX|![BASS FX](previews/guide/bassFx0.png)<br>BASS FX|![SCOPE808](previews/guide/scope808.png)<br>SCOPE808|
|![SCOPE SCROLL](previews/guide/scopeScroll.png)<br>SCOPE SCROLL|![SCOPE WAV](previews/guide/scopeWav.png)<br>SCOPE WAV|![SCOPE PULSE](previews/guide/scopePulse.png)<br>SCOPE PULSE|
|![SCOPE DRUMS](previews/guide/scopeDrums.png)<br>SCOPE DRUMS|![SCOPE NOISE](previews/guide/scopeNoise.png)<br>SCOPE NOISE|![VELOCITY](previews/guide/velocity.png)<br>VELOCITY|
|![AUTOMATION](previews/guide/automation.png)<br>AUTOMATION|![MONITOR](previews/guide/monitor.png)<br>MONITOR|![All eight windows](previews/guide/windowList.png)<br>All eight windows|
|![Stereo waveforms](previews/guide/stereo.png)<br>Stereo waveforms|![Full screen](previews/guide/diamondFull.png)<br>Full screen||

## Performance

| | | |
|---|---|---|
|![DJ](previews/guide/dj.png)<br>DJ|![SCENE](previews/guide/scene.png)<br>SCENE|![PERFORMANCE](previews/guide/performance.png)<br>PERFORMANCE|
|![LIVE FX](previews/guide/liveFx.png)<br>LIVE FX|![SETTINGS](previews/guide/settings.png)<br>SETTINGS|![MEMORY](previews/guide/memory.png)<br>MEMORY|
|![HOST](previews/guide/host.png)<br>HOST|![MIDI](previews/guide/midi.png)<br>MIDI|![MONITOR BAR](previews/guide/monitorBar.png)<br>MONITOR BAR|

## Pocket Worm

| | | |
|---|---|---|
|![Pocket Worm shortcut](previews/guide/wormShortcut.png)<br>Pocket Worm shortcut|![FRUIT](previews/guide/fruit.png)<br>FRUIT|![PAUSE](previews/guide/pause.png)<br>PAUSE|
|![FRUIT DMG](previews/guide/fruit-dmg.png)<br>FRUIT DMG|||

## Screen reference

| | | |
|---|---|---|
|![Songs shortcut](previews/guide/toolbarProject.png)<br>Songs shortcut|![Settings shortcut](previews/guide/toolbarSettings.png)<br>Settings shortcut|![Song menu](previews/guide/savePage.png)<br>Song menu|
|![Songs](previews/guide/songCopy.png)<br>Songs|![Tempo](previews/guide/tempo.png)<br>Tempo|![Mixer](previews/guide/mixer.png)<br>Mixer|
|![Empty kit](previews/guide/onlyKick.png)<br>Empty kit|![Amen kit](previews/guide/amenDrums.png)<br>Amen kit|![Lower rows](previews/guide/drumScroll.png)<br>Lower rows|
|![Noise decay](previews/guide/kickDecay.png)<br>Noise decay|![WAV conflict](previews/guide/conflict.png)<br>WAV conflict|![Painted rolls](previews/guide/hatRoll.png)<br>Painted rolls|
|![Hit controls](previews/guide/stepWindow.png)<br>Hit controls|![Roll counts](previews/guide/rollNumbers.png)<br>Roll counts|![Acid](previews/guide/bassAcid.png)<br>Acid|
|![Draw Wave](previews/guide/bassDrawList.png)<br>Draw Wave|![Sine](previews/guide/sineOsc.png)<br>Sine|![Pulse bass](previews/guide/pulseBass.png)<br>Pulse bass|
|![Modulation](previews/guide/mod.png)<br>Modulation|![Kick](previews/guide/moreKick.png)<br>Kick|![Drum rows](previews/guide/moreRows.png)<br>Drum rows|
|![Stopped](previews/guide/monitorOff.png)<br>Stopped|![Master mix](previews/guide/xyMIX.png)<br>Master mix|![Pulse 1](previews/guide/xyPU1.png)<br>Pulse 1|
|![Pulse 2](previews/guide/xyPU2.png)<br>Pulse 2|![Wave](previews/guide/xyWAV.png)<br>Wave|![Noise](previews/guide/xyNOI.png)<br>Noise|

## Reference

| | | |
|---|---|---|
|![Window descriptions](previews/guide/windows11.png)<br>Window descriptions|![Piano or sounds](previews/guide/polishHome.png)<br>Piano or sounds|![Drum controls](previews/guide/polishKit.png)<br>Drum controls|
|![Automation shortcut](previews/guide/polishInstrument.png)<br>Automation shortcut|||

## Returning to an edit

| | | |
|---|---|---|
|![Favorite recalled](previews/guide/favoriteRecall.png)<br>Favorite recalled|||

## Notes and hits

| | | |
|---|---|---|
|![Duplicate a note](previews/guide/copyReady.png)<br>Duplicate a note|![Bass slide](previews/guide/polishSlide2.png)<br>Bass slide|![Pulse triplet](previews/guide/polishRoll0.png)<br>Pulse triplet|
|![Drum step](previews/guide/polishHit.png)<br>Drum step|![Velocity](previews/guide/polishVelocity.png)<br>Velocity|![Pan](previews/guide/polishPan.png)<br>Pan|

## Playlist

| | | |
|---|---|---|
|![Linked bars in Playlist](previews/guide/polishAppend.png)<br>Linked bars in Playlist|||

## Comparing effects

| | | |
|---|---|---|
|![Original](previews/guide/dry.png)<br>Original|![With effect](previews/guide/wet.png)<br>With effect||

## PCM editing

| | | |
|---|---|---|
|![Sample window](previews/guide/trimFx2.png)<br>Sample window|![Step override](previews/guide/reverseNote3.png)<br>Step override||

## LFO

| | | |
|---|---|---|
|![LFO destination and depth](previews/guide/modLFO.png)<br>LFO destination and depth|||

## Volume curve

| | | |
|---|---|---|
|![Automation menu](previews/guide/auto11.png)<br>Automation menu|![Pitch before writing](previews/guide/pitch11.png)<br>Pitch before writing|![Curve preview](previews/guide/curvePreview.png)<br>Curve preview|
|![Points](previews/guide/modCurve.png)<br>Points|![Shortcuts](previews/guide/polishHelp.png)<br>Shortcuts||

## Undo and redo

| | | |
|---|---|---|
|![Undo or redo from the rack](previews/guide/polishHistory.png)<br>Undo or redo from the rack|||
