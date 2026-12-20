# Pocket DAW Simple

Make beats on Game Boy and Game Boy Color. Write harmony, melody, bass and drums, arrange patterns in the Playlist and save up to 17 songs.

**[Download the .gb ROM](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/simple/mobile/pocket-daw.gb)** · [Mobile emulator](https://papielguapo.github.io/Pocket-DAW/) · [Español](README.md)

| Templates | Mixer | Monitor |
|---|---|---|
| ![Editable songs](previews/simple-templates.png) | ![Mixer](previews/simple-mixer.png) | ![Scope and meters](previews/simple-monitor.png) |

On Android or iPhone, download the ROM above and load it in the emulator through **Proyectos → Abrir ROM .gb**. Back up your save with **Descargar .sav** before switching ROMs.

## Make your first beat

1. Press Start and choose **New Project → Empty** for a kick-only rack, or choose one of seven editable songs in **Templates**.
2. Select Drums, press Right to focus the grid, then press A. Add kicks on steps 1 and 9.
3. Move down to **+ Add**. Press A, switch banks with Left or Right, choose a sound with Up or Down and press A to add it.
4. Hold A on a free hi-hat step. Press A twice to change **Roll X** from 1 to 3 for a triplet. B returns to the rack.
5. Start toggles playback. Press Select to open the toolbar. Choose **Project → Slot**, then **Save / Save As** or **Open Song**.

![Building a drum rack](previews/simple-rack.png)

Kick stays first. Use B + Up or Down to move a row. Press Up on Kick or Select + Down to hide or restore rows without losing notes. The rack has five sample rows including Kick and four noise rows. They share the WAV and Noise outputs. Dark steps indicate voice conflicts.

## Notes and songs

| Piano Roll | Playlist |
|---|---|
| ![Note editor](previews/simple-note.png) | ![Track arrangement](previews/simple-playlist.png) |

| Individual hit | Active channels | Bass effects |
|---|---|---|
| ![Drum Note](previews/simple-drum-note.png) | ![Mixer](previews/simple-active-mix.png) | ![Bass FX](previews/simple-bass-fx.png) |

- In the drum piano roll, hold A on a hit to adjust Pitch, Velocity, Roll and Pan with Left or Right. AUTO follows the mixer. LEFT, MID and RIGHT affect only that hit and its repeats in the pattern. B returns to the roll.
- The pattern list shows which tracks contain notes. KIT means drums. Choose a row with Up or Down and press A to open the playlist.
- Press B + A on a drum row to edit its pitch in the piano roll. Press A to draw, hold A to edit, or move past step 16 to continue into another pattern.
- Press B + Select for **Select + Copy**. Mark the phrase and confirm with A. Choose **Paste Here** in the destination channel and use the D-pad to position and transpose it.
- In Playlist, press A to place a pattern or hold A for clip options. **Make Unique** creates an independent copy if a pattern slot is free.

## Sound design

![Pulse modulation and WAV Design](previews/simple-waves.png)

- In **OSC / ADSR**, press Select for **MOD / PRESET**. Choose from 16 pulse tones, then adjust PWM, detune, vibrato and arpeggio.
- Select + A from a pulse opens **WAV Design**. Choose a shape or your own 32-point drawing. Applying a shape replaces the drawing and changes the bass sound, including the 808. B cancels.
- Hold A on PU1, PU2, BAS or DRM in **Mixer**. Use Up and Down to scroll, Left and Right to adjust and A to audition while stopped. Ducking and Crossfade are session settings.
- In **Monitor**, Left and Right switch sources. A freezes the display while playback continues. Meters estimate activity. APU indicates digital chip readings. SIM shows an approximation.
- In **Project → DJ / Link**, select a pattern with Left and Right and queue or cancel it with A. Press Select for link settings.

## Build

Set `GBDK_ROOT` and run `build.ps1` with Python available. The ROM is written to `build/pocket-daw.gb`. Run `editor.ps1` to build Pocket DAW Studio for Windows, which supports sample editing, song transfers and LSDj sequence conversion.

256 KiB ROM · MBC5 · 128 KiB SRAM · [Changelog](CHANGELOG.md)
