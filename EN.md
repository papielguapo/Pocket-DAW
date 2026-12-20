# Pocket DAW Simple

[Simple ROM](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/simple/mobile/pocket-daw.gb) · [Previous branch](https://github.com/papielguapo/Pocket-DAW/tree/pocket-2-alpha7)

The default branch is `simple`. Hold A on PU1, PU2, BAS or DRM in the Mixer to open the instrument panel. Up and Down scroll through four rows, keeping the 144 × 48 waveform in view. Left and Right edit values. Tap A to audition while stopped or open Automation. B returns to the previous view. The mixer remembers each strip's position.

The display uses the start of the active sample, the oscillator shape or an illustrative noise trace. Open the mixer from the drum rack to select a specific percussion lane. Solo applies to the whole drum bus. Ducking gives the drum sample priority over the 808 during an overlap. Crossfade smooths that handoff. These two switches last for the current session. Save format v9 is unchanged.

## Building a drum rack

Empty starts with Kick and + Add. Move down to + Add and press A. Use Left and Right for banks, Up and Down for sounds, A to add and B to cancel. Choose different sounds from the same family if you like. B + Up or Down moves a row and keeps its notes. Kick stays at the top. Press Up on Kick to manage hidden rows. The rack has five PCM slots including Kick and four noise slots.

Hold A on a pad to open Roll X. An empty pad gets a hit if the voice is free. Press A twice from 1 to make a triplet. The same panel has Pitch, Velocity and Piano Roll. Use Change Sound to replace a sound within its engine.

## Monitor

From the rack, press Select, Left and A to open the last toolbar icon. Start toggles playback. Left and Right cycle through MIX, PU1, PU2, WAV and NOI. A freezes the display while playback continues. B returns to the editor. Select reopens the toolbar.

The meters estimate activity from sequencer levels with short peak markers. Sampled drums and bass share WAV. APU indicates samples from the Game Boy Color digital channel outputs before panning. SIM shows an approximation using oscillator settings, channel levels and PCM blocks when live readings are unavailable.

![Mixer](previews/simple-mixer.png) ![Monitor](previews/simple-monitor.png)

## Previous release · Alpha 7

[Download](https://github.com/papielguapo/Pocket-DAW/releases/tag/v2.0.0-alpha.7) · [Gallery](Gallery.md) · [Español](README.md)

![Screens](previews/overview20.png)

Back up your save first. Use an MBC5 cartridge or emulator with 128 KiB battery RAM. The primary target is Game Boy Color. Original Game Boy redraws can lag during sample playback.

## [Launch Pocket DAW Mobile](https://papielguapo.github.io/Pocket-DAW/)

Open in Safari on iPhone or Chrome on Android and choose Add to Home Screen. Tap Start for audio. Save in the ROM first and download a .sav backup from Proyectos before switching browsers or removing the app. Mobile supports local ROMs, saves, .pdaw projects, MIDI export, LSDj import and base sample replacement. Export your modified .gb to keep the kit. The emulator uses the GB Studio build of [binjgb](https://github.com/binji/binjgb).

New Project includes seven 16-bar instrumental arrangements. Mask Off (Future), Dior (Pop Smoke), Despacito (Luis Fonsi and Daddy Yankee), N.Y. State of Mind (Nas), Montagem Coral (DJ Holanda and collaborators), Gassed Up (Nebu Kiniza) and Shine N Peace (Nettspend) use synthesized and sequenced parts. Original artist recordings are not included.

Windows Studio can convert a selected LSDj save slot or .lsdsng file into .pdaw or a fresh .sav. Pick a starting phrase for up to eight phrases per voice. Reverse conversion requires a .pdaw song and your own .lsdsng instrument template. Both directions approximate pitches, timing and instruments. Effects, tables, kits, rolls and tempo changes do not transfer. Check the result in LSDj before use. File format reference and tests use [libLSDJ](https://github.com/stijnfrishert/libLSDJ).

## Plugg and jerk

Choose Start → Templates → Gassed Up (149 BPM, G minor) or Shine N Peace (162 BPM, C minor). Press A to open, then Start to play. Each arrangement has eight patterns and loops after 16 bars. The 11-character save name for Shine N Peace is SHINE N PCE. Both .pdaw files are in the Songs folder of the download.

## Bass, percussion and editing

Open Bass Sound and use left/right to switch between the native wave oscillator with ADSR and a pitched 808. Bass Design offers sample selection and Select opens drive, glide and decay. The notes stay in place.

Drums combines five sample lanes (W) and four noise lanes (N). Tap A to paint, hold A to edit pitch, velocity or Roll X. Set it to 3 for a triplet within one step. B + A opens that lane’s piano. Tap at a different height to retune or the same height to delete. B returns to the rack. One W and one N can start together.

Hold A on a blocked sample step. Xfade + Resume blends a playing 808 into the sample over four PCM blocks and brings it back on the next free step if audio and note time remain. Cut + Resume retriggers a native oscillator. Cut Bass shortens a previous note. Replace removes the conflicting event. The crossfade uses a single physical wave output and has no sidechain detector.

Press B + Select in a piano or the drum rack. Select + Copy marks a range. Move horizontally and press A to copy. Open the target lane, press B + Select and choose Paste Here. Move left/right, transpose up/down and confirm with A. Copy Row takes 16 steps. Paste replaces the selected span including rests. Drum lanes retain pitch, rolls and velocity. Copy Drums and Paste Drums transfer the full rack with confirmation. Copy Pattern and Paste Pattern transfer the complete pattern. Undo and Redo cover the last edit.

## Continuous Piano Roll

Hold A and move right from step 16 to write step 1 in the next pattern. A + Left crosses back from step 1. Follow the active PAT in the toolbar. Existing notes are preserved as you move. An empty adjacent bar is linked on the first valid note. Explicit chains keep their order.

![Pattern change](previews/paint20.png)

## From beat to song

1. Press Start and choose New Project. Select Empty or a template. Try Trap at 140 BPM with triplet hats, Drill at 144 with a Phrygian bass response, or Reggaeton at 96 with alternating percussion patterns.
2. Choose a voice with up/down. Left/right switches between instrument and sequence. A opens or paints. B returns. Start toggles playback. Tap Select for the toolbar. Up opens tempo, mode and pattern controls. A cycles fields.
3. In Groove / Scale, left/right changes the writing guide. Press A on Scale or Key before changing the value to adapt existing notes. Pick the target, Start to audition, A to commit or B to cancel. Edit Tools → Undo restores the previous state. Seven-note scales map by degree. Chromatic, pentatonic and out-of-scale notes use nearest pitch. Out-of-range edits are blocked.
4. Hold A on a note for properties. Scroll past the last step to extend a chain. Eight unique patterns can be reused across 16 bars. Hold A on a drum step to open its piano or change Roll X. On a blocked sample step, hold A to shorten a previous Wave note or replace a competing hit. PCM tails are not tracked automatically.
5. In Playlist hold A on a clip for Make Unique. Only the chosen clip points to the new pattern. Mixer left/right selects a strip. A cycles controls and up/down adjusts values. Meters estimate activity.
6. Project offers 17 slots. Tap Select in Settings for memory usage. Live profile reduces animation.

## Live

Open Project → DJ / Link. Choose a pattern with left/right and queue or cancel with A. Down selects a voice to mute. Hold down and press Select for Playlist bar cues. Hold up and press Select for bar, half-bar, quarter-bar or next-step quantization. Short cues retain the current beat position. Select alone opens Link.

Use one GB HOST and one GB FOLLOW. Arm the follower first. Connect audio outputs separately. External MIDI modes are mutually exclusive. Serial emulation does not establish hardware timing or compatibility with LSDj, GB-303 or ArduinoBoy.

In DJ Live press ↑ ↑ ↓ ↓ ← → ← →. A pauses or retries. Select restarts in automatic visualizer or manual mode. Automatic play follows transport and leaves your record untouched. B exits while the song keeps playing.

## Windows Studio

![Windows Studio](previews/studio20.png)

Open a ROM, select a slot and variant, import WAV and export a copy. Start plays on startup, save and load. Public builds use synthetic audio. For project tools choose a slot and a v9 save. Extract a .pdaw project, restore to a fresh copy or export MIDI. Keep the matching sample ROM.

MIDI import uses a populated v9 slot as an instrument template. It reads PPQ format 0/1, first eight 4/4 bars, sixteenth-note resolution, channels 1–4 for voices, 5 for 808 and 10 for percussion. Timing, chords, velocity and effects are simplified. Check the result before performing.

Build on Windows with GBDK_ROOT set, Python 3, numpy, soundfile and .NET Framework 4.x. Run build.ps1 then editor.ps1. See the Spanish guide for test commands. Expanded banks and physical link validation remain open.
