# Pocket DAW Simple

Haz beats en Game Boy y Game Boy Color. Combina armonía, melodía, bajo y batería, organiza patrones en la Playlist y guarda hasta 17 canciones.

**[Descargar la ROM .gb](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/simple/mobile/pocket-daw.gb)** · [Abrir el emulador móvil](https://papielguapo.github.io/Pocket-DAW/) · [English](EN.md)

| Templates | Mixer | Monitor |
|---|---|---|
| ![Plantillas editables](previews/simple-templates.png) | ![Mezclador de cinco tiras](previews/simple-mixer.png) | ![Onda y cuatro medidores](previews/simple-monitor.png) |

**Android y iPhone** · Descarga la ROM de arriba. Abre el emulador y elige **Proyectos → Abrir ROM .gb** para cargar Simple. Si ya tienes canciones, usa **Descargar .sav** antes de cambiar de ROM.

## Tu primer beat

1. Pulsa **Start** y elige **New Project → Empty** para empezar con Kick. En **Templates** también tienes siete canciones editables de trap, drill, reguetón, boom bap, montagem, plugg y jerk.
2. En **Channel Rack**, baja hasta **Drums**, pulsa **→** para seleccionar la cuadrícula y abre con **A**. Prueba a colocar el kick en los pasos 1 y 9.
3. Baja a **+ Add** y pulsa **A**. Cambia de banco con **← →**, elige un sonido con **↑ ↓** y confirma con **A**. Puedes añadir varios hi-hats distintos.
4. Mantén **A** en un paso libre del hi-hat. Se crea el golpe y se abre **Roll X**. Pulsa **A** dos veces para pasar de 1 a 3 y escuchar un tresillo. **B** vuelve al rack.
5. Pulsa **Start** para escuchar el bucle. Con **Select** abres la barra de ventanas. En **Project → Slot** elige una ranura y usa **Save / Save As**. Para recuperar la canción, selecciona su ranura y pulsa **Open Song**.

![De Kick y Add al editor de tresillos](previews/simple-rack.png)

## Controles de Drums

| Acción | Control |
|---|---|
| Pintar o quitar un golpe | Pulsa A |
| Ajustar pitch, velocidad, paneo y repeticiones | Mantén A en el paso |
| Afinar una fila en el piano roll | B + A |
| Sustituir el sonido de la fila | Mantén A y elige Change Sound |
| Mover la fila con sus notas | B + ↑ o ↓ |
| Quitar o recuperar filas en toda la canción | Pulsa ↑ en Kick o Select + ↓ y cambia cada fila con A |

Kick se queda primero. Las filas que quites conservan sus pasos. El proyecto guarda el orden y los sonidos. Hay cinco filas de samples **W**, incluida Kick, y cuatro de ruido **N**. Comparten dos salidas físicas, WAV y Noise. Los pasos oscuros indican conflictos de voz.

## Piano Roll y Playlist

| Editar una nota | Organizar la canción |
|---|---|
| ![Longitud, velocidad y altura](previews/simple-note.png) | ![Patrones por pista](previews/simple-playlist.png) |

- **Piano Roll** · A dibuja una nota. Mantén A para editarla. Cruza el paso 16 con → para continuar en otro patrón. En **Groove / Scale** puedes limitar las notas a una escala.
- **Copiar frases** · Pulsa B + Select y elige **Select + Copy**. Marca el final con ← → y confirma con A. En el canal de destino abre **Paste Here**, ajusta la posición y altura con la cruceta y confirma con A.
- **Playlist** · Pulsa A para colocar un patrón o mantén A para abrir sus opciones. **Make Unique** crea una copia independiente si queda una ranura libre.

## Síntesis y mezcla

Selecciona el nombre del instrumento con **A** y abre **OSC / ADSR**. Usa **↑ ↓** para desplazarte, **← →** para ajustar y **A** para escuchar con la canción parada.

![Modulación, presets y diseño de ondas](previews/simple-waves.png)

| Golpe individual | Canales activos | Efectos del bajo |
|---|---|---|
| ![Drum Note](previews/simple-drum-note.png) | ![Mixer](previews/simple-active-mix.png) | ![Bass FX](previews/simple-bass-fx.png) |

- **PU1 y PU2** · Pulsa Select para abrir **MOD / PRESET**. En **Tone** puedes elegir entre 16 timbres y ajustar PWM, afinación, vibrato y arpegio.
- **WAV Design** · Desde un pulso, Select + A abre doce formas y tu dibujo de 32 puntos. B cancela. A aplica la selección al canal del bajo y abre el editor. Elegir otra forma sustituye el dibujo anterior y cambia el sonido del bajo, incluido el 808.
- **Drum Note** · En Drums, pulsa B + A para abrir el piano roll. Mantén A en un golpe y ajusta Pitch, Velocity, Roll o Pan con izquierda y derecha. AUTO sigue al mixer. LEFT, MID y RIGHT afectan solo a ese golpe y sus repeticiones dentro del patrón. B vuelve al piano roll.
- **Pattern** · Cada fila indica qué pistas tienen notas. KIT corresponde a la batería y EMPTY indica un patrón vacío. Usa arriba y abajo para elegir y A para abrir la playlist.
- **Mixer** · Mantén A sobre PU1, PU2, BAS o DRM para abrir su panel. Ducking y Crossfade controlan la transición entre el 808 y los samples. Ambos ajustes duran hasta que cierres la sesión.
- **Monitor** · En la última pestaña, ← → alterna entre MIX, PU1, PU2, WAV y NOI. A congela la imagen mientras continúa el audio. Los medidores estiman actividad. APU indica lecturas digitales del chip y SIM una onda aproximada.

| Mezclador del 808 | Ajustes de transición |
|---|---|
| ![Volumen y panorama](previews/simple-808.png) | ![Ducking y crossfade](previews/simple-scroll.png) |

## Directo y archivos

En **Project → DJ / Link**, elige un patrón con ← → y pulsa A para preparar o cancelar el cambio. Baja hasta una pista para silenciarla con A. Select abre la configuración de enlace.

**Pocket DAW Studio para Windows** permite editar samples, extraer e importar canciones y convertir secuencias de LSDj. La conversión requiere revisar los instrumentos de destino. Para compilar la aplicación, ejecuta `editor.ps1`.

## Compilar la ROM

Configura `GBDK_ROOT` con la ruta de GBDK y ejecuta `build.ps1` desde la raíz con Python disponible. El resultado se guarda en `build/pocket-daw.gb`.

Para las pruebas, instala Node.js y configura `binjgb` en `tools/local.json` con la carpeta que contiene `binjgb.js` y `binjgb.wasm`.

```powershell
node tests/emulate.cjs cgb main
node tests/emulate.cjs cgb freeRack
node tests/emulate.cjs dmg freeRack
```

ROM de 256 KiB · MBC5 · SRAM de 128 KiB · [Registro de cambios](CHANGELOG.md)
