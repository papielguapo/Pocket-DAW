# Pocket DAW Simple

**[Descargar la ROM de Simple](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/simple/mobile/pocket-daw.gb) · [Rama secundaria Alpha 7](https://github.com/papielguapo/Pocket-DAW/tree/pocket-2-alpha7) · [English](EN.md)**

La rama principal es `simple`. Conservamos el código anterior en `pocket-2-alpha7` y la versión histórica en `main`. Puedes probar Simple desde [Pocket DAW Mobile](https://papielguapo.github.io/Pocket-DAW/) con **Proyectos → Abrir ROM .gb**. Haz una copia de tu .sav antes de cambiar de ROM.

## Instrument y OSC / ADSR

En el rack pulsa **A** sobre el nombre del canal. Usa **↑ ↓** para recorrer las once opciones de Instrument y **A** para abrir la seleccionada. En OSC / ADSR ajusta con **← →**, escucha con **A** y pulsa **Select** para abrir la modulación. Si eliges DRAW en el oscilador WAV, **Select + A** abre el editor de onda.

![Instrument y oscilador](previews/simple-instruments.png)

## MOD / PRESET y WAV Design

Pulsa **Select** en OSC / ADSR para abrir MOD / PRESET. Usa ↑ ↓ para desplazarte, ← → para ajustar y A para usar las acciones. B vuelve al oscilador.

Los pulsos PU1 y PU2 tienen cuatro anchuras nativas. Desde un pulso pulsa **Select + A** para abrir WAV Design. Con ← → elige entre tu dibujo y doce formas iniciales. B cancela. A aplica la selección al canal WAV del bajo y abre el editor de 32 puntos. Elegir una forma nueva sustituye el dibujo anterior y cambia el sonido del bajo, incluido el 808. Los patrones de PU1 y PU2 permanecen en sus canales.

![Modulación y diseño WAV](previews/simple-waves.png)

## Timbres de PU1 y PU2

En **OSC / ADSR** pulsa **Select**. En **Tone** usa ← → para probar Clean, Soft, Hollow, Pluck, Bell, Organ, Lead, Pad, Sub, Tick, Acid, Min Arp, Maj Arp, Glass, Brass y Wobble. Cada selección sustituye los ajustes del pulso activo. PWM cambia el ancho del pulso durante la nota. Detune afina en pasos del registro de frecuencia de Game Boy. Puedes ajustar vibrato, velocidad del LFO, arpegio y octava. **Save Preset** guarda también la modulación. El sonido sigue saliendo por PU1 o PU2.

## Drums a tu gusto

**Empty** y **Custom BPM** empiezan con Kick y **+ Add**. Las plantillas conservan sus instrumentos. Baja a + Add y pulsa A para abrir el navegador con la onda del sonido. Cambia de banco con ← → y de sonido con ↑ ↓. A añade la fila al final y B cancela.

- **B + ↑ ↓** mueve la fila completa sin cambiar las notas. Kick se mantiene primero.
- **Mantén A** en un paso libre para crear el golpe y abrir Roll X. Pulsa A para ir cambiando el número de golpes o usa ← → para ajustarlo entre 1 y 4. 3 da un tresillo. En un golpe existente se abre el mismo menú sin borrarlo.
- **Piano Roll** abre la afinación del golpe. B vuelve al rack. **Change Sound** cambia el sonido de la fila dentro de su motor.
- **↑ en Kick** o **Select + ↓** abre el gestor. A quita o recupera una fila en todos los patrones. Los pasos se conservan. B vuelve al rack.
- Hay cinco filas de samples W contando Kick y cuatro de ruido N. Puedes repetir familias con variantes independientes. Las filas comparten los canales físicos WAV y Noise. Si una familia está llena, cambia de banco o recupera espacio quitando una fila.

![Rack y edición de golpes](previews/simple-rack.png)

## Mixer y Monitor

| Faders de las cinco tiras | Osciloscopio y medidores |
|---|---|
| ![Mixer con guías y faders](previews/simple-mixer.png) | ![Monitor de los cuatro canales](previews/simple-monitor.png) |

Desde el rack pulsa **Select**, luego **←** y **A** para abrir **Monitor**, el último icono de la barra. Pulsa **Start** para escuchar el beat. Con **← →** alternas entre la mezcla y PU1, PU2, WAV o NOI. **A** congela y libera la imagen mientras sigue sonando la canción. **B** vuelve al editor y **Select** abre la barra.

Los medidores estiman la actividad de cada canal a partir de las notas y sus niveles. El bajo y las muestras de batería comparten WAV. NOI recoge la percusión de ruido. La marca superior conserva brevemente los picos. **APU** indica lecturas digitales de la Game Boy Color antes del panorama. **SIM** identifica una onda aproximada basada en los osciladores, los niveles y los bloques PCM cuando esas lecturas no están disponibles.

## Una onda fija y cuatro controles a la vista

| Primeros ajustes | Al bajar en la lista |
|---|---|
| ![Volumen, pan, drive y glide](previews/simple-808.png) | ![Ducking y crossfade bajo la misma onda](previews/simple-scroll.png) |

1. En el Channel Rack elige BASS, pulsa Select y abre Mixer. Sitúate en BAS. **Mantén A** para abrir la ventana. Un toque breve sigue cambiando el control del mezclador.
2. Usa **↑ ↓** para desplazarte y **← →** para ajustar. La ventana recuerda tu posición en cada tira. La barra lateral y el contador indican cuánto queda.
3. Con la canción parada, pulsa **A** para escuchar. En Automation, A abre la edición de volumen. **B** regresa a la ventana y otra pulsación devuelve al mezclador. Start inicia o detiene la reproducción.

La gráfica de 144 × 48 píxeles muestra el comienzo del sample activo o la forma del oscilador. Noise usa una representación aproximada. En DRM se muestra el sonido seleccionado desde Drums, o el kick si entras desde el rack general. El control SOLO afecta a toda la tira de batería.

En el 808, **Ducking** da prioridad a un golpe PCM que coincide con el bajo. **Crossfade** suaviza la transición. Desactivar Ducking permite la mezcla PCM sin atenuación automática. Ambos interruptores se mantienen durante la sesión y no se escriben en el archivo de la canción. La ROM usa el formato de guardado v9.

## Descargas de la versión anterior · Alpha 7

**[▶ Tocar en el móvil](https://papielguapo.github.io/Pocket-DAW/) · [Descargar el pack](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.7/Pocket-DAW-20-alpha7.zip) · [ROM para Game Boy](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.7/Pocket-DAW-20-alpha7.gb) · [Studio para Windows](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.7/Pocket-DAW-Studio-20-A7.exe)**

Crea beats en Game Boy Color con dos pulsos, un canal de onda y uno de ruido. Dibuja notas, monta la canción en la Playlist y lánzala desde DJ Live. Puedes probar la misma ROM en el navegador sin preparar un cartucho.

[English](EN.md) · [Galería](Gallery.md) · [Cambios](CHANGELOG.md) · [Código de la Alpha 7](https://github.com/papielguapo/Pocket-DAW/tree/v2.0.0-alpha.7) · [Versión 0.3](https://github.com/papielguapo/Pocket-DAW/releases/tag/v0.3.0)

## Nuevas plantillas de plugg y jerk

Pulsa **Start → Templates** y elige **Gassed Up** o **Shine N Peace**. Pulsa **A** para abrir la plantilla y **Start** para escucharla. Guarda tu proyecto actual antes de cambiar. Elige otra ranura para conservar ambas canciones.

| Plugg · Nebu Kiniza | Jerk · Nettspend |
|---|---|
| ![Gassed Up](previews/v2-plugg.png) | ![Shine N Peace](previews/v2-jerk.png) |
| [Gassed Up · 149 BPM](https://music.apple.com/us/song/1146967489) | [Shine N Peace · 162 BPM](https://music.apple.com/us/song/1699840556) |
| Sol menor, bajo Chip Sub, caja y hats con swing | Do menor, bajo GB Grit, clap y deslizamientos de 808 |

Los dos arreglos adaptan los motivos instrumentales a las cuatro voces de Game Boy. Puedes editar ocho patrones y reutilizarlos en los 16 compases de la Playlist. Los archivos **Gassed-Up.pdaw** y **Shine-N-Peace.pdaw** están en la carpeta **Songs** del pack. El nombre del segundo guardado se abrevia a **SHINE N PCE** para que quepa en los 11 caracteres disponibles.

## Graba un bajo y una batería

| BASS | DRUMS | Piano de percusión |
|---|---|---|
| ![Oscilador](previews/v2-basswav.png) | ![Rack](previews/v2-combined.png) | ![Afinar el kick](previews/v2-percpiano.png) |

1. En **BASS** abre **Bass Sound** y usa ← → para elegir **Bass WAV** o **808 Bass**. Cambiar de sonido conserva el piano. En **Bass Design** ajusta la onda y ADSR del sintetizador. Para un 808 cambia el sample, pulsa Select y ajusta Drive, Glide o Decay.
2. En **DRUMS** enfoca la secuencia con → y pulsa A. Hay cinco filas de samples **W** y cuatro de ruido **N**. Puedes combinar un W y un N en el mismo paso. Los huecos oscuros señalan la voz ocupada.
3. Pulsa **A** para pintar. Mantén **A** en el golpe y ajusta **Roll X** con ← →. El valor **3** reparte tres disparos en ese paso. **Velocity** controla la intensidad y **Pitch** la altura. Con **B + A** abres el piano. Pulsa A en otra altura para afinar, A en la misma para borrar y B para volver a la fila. En el piano, Select + ← → cambia el roll. En el rack puedes mantener A y moverte en horizontal para pintar o borrar una serie de golpes.
4. Si el sample coincide con una nota de bajo, mantén **A** sobre la casilla oscura. **Xfade + Resume** cruza el 808 con el golpe y devuelve el bajo al paso siguiente si aún queda nota y audio. Para WAV nativo, **Cut + Resume** interrumpe el oscilador y vuelve a dispararlo. **Cut Bass** acorta la nota anterior. **Replace** elimina el evento en conflicto. Cancel conserva todo.

El fundido de samples se calcula por software en cuatro bloques de audio por transición. La salida física sigue siendo un solo canal WAV. No hay compresor sidechain ni detección de todas las colas de samples. Los golpes consecutivos pueden retrasar la vuelta del bajo.

## Copiar una frase, una fila o un patrón

| Selección | Destino | Tresillo |
|---|---|---|
| ![Rango de notas](previews/v2-selection.png) | ![Pegar y transportar](previews/v2-paste.png) | ![Roll X3](previews/v2-triplet.png) |

Abre **B + Select** desde un piano o DRUMS. Para duplicar una melodía en otro canal, elige **Select + Copy**, marca el final con ← → y confirma con A. En el piano de destino elige **B + Select → Paste Here**. Sitúa la frase con ← →, cambia semitonos con ↑ ↓ y pulsa A. B cancela. Si hay una voz ocupada o una nota fuera de rango o escala, corrige el destino o la altura. Las notas de los pulsos empiezan una octava por encima del mínimo de BASS.

| Acción | Qué se copia |
|---|---|
| Copy Row → Paste Here | Los 16 pasos del canal o fila. Las notas conservan sus duraciones y los golpes entre filas conservan tono, roll y velocidad. El sonido sigue siendo el del destino. |
| Copy Drums → Paste Drums | La batería del patrón con sus nueve filas. Pide confirmación y mantiene el bajo y las melodías. |
| Copy Pattern → Paste Pattern | El patrón completo en otro PAT. Si hay contenido pide confirmación. |
| Duplicate Pat | El patrón completo en el PAT siguiente. |

Al pegar se sustituye el tramo elegido, incluidos sus silencios. **Undo** y **Redo** permiten revisar el último cambio. En la Playlist, **Make Unique** crea una copia independiente para un solo clip.

## Piano Roll continuo

Mantén **A** y pulsa **→** en el paso 16. El cursor pasa al paso 1 del siguiente patrón y pinta ahí mismo. Con **A + ←** en el paso 1 vuelves al final del anterior. El número **PAT** de la barra superior indica qué patrón estás editando.

![Paso 16 de PAT01 y paso 1 de PAT02 con A pulsado](previews/paint20.png)

| Gesto | Resultado |
|---|---|
| ← o → | Recorrer los pasos sin escribir. Al cruzar un borde cambia PAT. |
| A + ← o → | Pintar al desplazarte. Se conservan las notas que ya estaban en el camino. |
| A sobre una nota | Quitarla con un toque o mantener pulsado sin mover la cruceta para abrir sus propiedades. |
| B + ← o → | Cambiar de patrón manteniendo la columna en el piano melódico. |

Si ya existe una cadena, la cruceta sigue su orden. En un proyecto nuevo, **NEW BAR** indica que el siguiente patrón está libre. La primera nota válida lo enlaza. Pasar a un patrón ya ocupado no lo añade automáticamente a la Playlist. Hay ocho patrones independientes. Puedes reutilizarlos en cadenas de hasta 16 compases.

## Del primer beat al directo

![Rack, piano, escalas, mixer, conflictos WAV, clips, directo, Pocket Worm y memoria](previews/overview20.png)

## [Abrir en Android o iPhone](https://papielguapo.github.io/Pocket-DAW/)

En Safari pulsa Compartir → Añadir a pantalla de inicio. En Chrome usa el menú → Instalar aplicación. Toca Start para activar el sonido. Los controles admiten combinaciones con dos dedos. La primera carga requiere conexión. Guarda en Project → Save y descarga el .sav desde Proyectos antes de cambiar de navegador o desinstalar. La memoria local puede borrarse. El botón de pausa congela la consola, mientras que Start controla la canción.

La app móvil usa [binjgb](https://github.com/binji/binjgb) compilado para GB Studio. Abre .gb y .sav, intercambia proyectos .pdaw, importa las primeras ocho frases de LSDj, exporta MIDI y cambia los seis samples base y el inicio. Descarga la ROM modificada para conservar los cambios de audio. Los archivos que abras se procesan en tu dispositivo.

## Siete versiones instrumentales

![Plantillas](previews/songs20.png)

New Project y Templates abren arreglos editables de 16 compases. Demo abre Mask Off. Cada versión se ha secuenciado para cuatro voces, con intro, variaciones y cierre. Los BPM indicados corresponden a estos arreglos. No incluyen grabaciones de los artistas.

| Estilo | Proyecto | Artista | BPM |
|---|---|---|---|
| Trap | Mask Off | Future | 150 |
| Drill | Dior | Pop Smoke | 142 |
| Reguetón | Despacito | Luis Fonsi y Daddy Yankee | 89 |
| Boom bap | N.Y. State of Mind | Nas | 84 |
| Chiptune | Montagem Coral | DJ Holanda, MC GW, MC TH y MC Cyclope | 133 |
| Plugg | Gassed Up | Nebu Kiniza | 149 |
| Jerk | Shine N Peace | Nettspend | 162 |

## Conversor de canciones para Windows

- **LSDj → Pocket DAW**. Abre .lsdsng o un .sav LSDj de 128 KiB. Elige la memoria de trabajo o una canción de la lista. Indica la primera frase y exporta hasta ocho seguidas como .pdaw o como una ranura de un nuevo .sav.
- **Pocket DAW → LSDj**. Extrae una canción .pdaw y elige una plantilla .lsdsng propia con instrumentos Pulse, Wave y Noise. Recibirás un archivo nuevo con la secuencia adaptada. Revisa la asignación de instrumentos en LSDj.
- La conversión es experimental. Cambian octavas, duraciones y timbres. Se concatenan cadenas por voz y se omiten tablas, efectos, kits, cambios de tempo y rolls. El formato se ha contrastado con [libLSDJ](https://github.com/stijnfrishert/libLSDJ). Conserva siempre los originales.

## Primer beat

Pulsa **Start → New Project**. Prueba Mask Off a 150 BPM, Dior a 142 o Despacito a 89. Para empezar sin notas elige Empty. Haz una copia de tu .sav antes de probar esta alpha. La ROM usa MBC5 con batería y 128 KiB de SRAM.

1. En **Channel Rack** sube y baja para elegir Harmony, Melody, Bass o Drums. Izquierda y derecha cambian el foco entre el instrumento y su secuencia. A abre la selección. B vuelve. Start reproduce y detiene.
2. Pulsa y suelta Select para abrir la barra. Elige Rack, Browser, Piano, Mixer, Playlist, Project o Monitor con izquierda y derecha. Arriba accede al tempo, modo y patrón. A alterna los campos. En Browser, mantén A para guardar un favorito por categoría y usa Select para recuperarlo.
3. En **Piano Roll** pulsa A en una celda libre para dibujar. Mantén A en una nota para editarla. La cruceta salta las filas oscuras cuando hay escala activa. Al avanzar después del paso 16 puedes encadenar el siguiente patrón. Los ocho patrones únicos admiten cadenas con repeticiones de hasta 16 compases.
4. Abre **Groove / Scale** desde el nombre del instrumento. En Scale o Key, izquierda y derecha ajustan la guía sin reescribir notas. Pulsa A antes de cambiar el valor si quieres adaptar las notas. En la ventana, izquierda y derecha eligen destino, Start reproduce la propuesta, B cancela y A aplica. Usa Edit Tools → Undo para revertir. Entre escalas de siete notas se conservan grados. En pentatónica, cromática o notas ajenas se busca la altura válida más cercana. Los antiguos pasos 808 conservan sus rolls. La ROM bloquea cambios fuera de rango.
5. En **Drums**, usa ↑ y ↓ para recorrer los samples y Noise. Con B + A abre el piano de la fila. Mantén A en un golpe para cambiar su tono, velocidad, repeticiones o sonido.
6. En **Playlist** pulsa A para pintar y mantén A para las opciones. Make Unique copia el patrón a una ranura libre y cambia solo el clip seleccionado. Con el banco lleno se conserva el original. En Mixer usa izquierda y derecha para elegir tira, A para cambiar control y arriba o abajo para ajustar. Los medidores estiman actividad.
7. En **Project** elige Slot, Save o Open. Settings → Select muestra las cabeceras ocupadas y patrones con contenido. El perfil Live reduce animaciones. Studio las reactiva.

## Tres ejercicios

- **Trap**. Elige Minor y escribe un motivo con tónica, tercera menor y quinta. Deja espacio para un 808. Abre los hats de Noise y cambia Roll X a 3 en el paso anterior a la caja.
- **Drill**. Prueba Phrygian. Alterna la tónica con su segunda menor y reserva el final del compás para una respuesta del bajo. Haz única la última repetición y cambia el último golpe.
- **Reggaetón**. Empieza por la plantilla de 96 BPM. Silencia el bajo para escuchar el ritmo. Alterna dos patrones y deja un hueco en Bass para un golpe de percusión.

## Directo y Pocket Worm

En Project → DJ / Link, izquierda y derecha eligen patrón y A prepara o cancela. Abajo selecciona una voz y A la silencia. Mantén abajo y pulsa Select para alternar patrón y compás de Playlist. Mantén arriba y pulsa Select para cambiar la cuantización entre un compás, medio, un cuarto y el siguiente paso. Un cambio corto conserva la posición del pulso. Select solo abre Link.

Para dos consolas elige un único GB HOST y un GB FOLLOW con cable Game Link. Prepara el receptor antes de iniciar la maestra y lleva cada salida de audio al mezclador. MGB IN, LSDJ OUT y SYNC IN son modos separados. Las pruebas de emulación no verifican la latencia real, LSDj, GB-303 ni ArduinoBoy. La sincronización no transfiere proyectos.

En DJ Live pulsa ↑ ↑ ↓ ↓ ← → ← →. A pausa o reintenta. Select reinicia y alterna juego y visualizador automático sincronizado al secuenciador. El modo automático conserva el récord manual. B regresa al directo. Con reloj externo, mantén el reloj activo.

## Pocket DAW Studio · Windows

![Editor](previews/studio20.png)

Abre una ROM y elige una categoría y variante. Importa WAV, escucha y exporta una copia. El sonido Start también se usa al guardar y abrir. El paquete público contiene un kit sintetizado y una señal de arranque alternativa.

Elige una ranura del 1 al 17 y abre un guardado v9 para extraer .pdaw, restaurar a una copia o exportar MIDI. Un .pdaw incluye secuencia, parámetros y mezcla. Usa la misma ROM para conservar el timbre de los samples.

La importación toma una ranura v9 válida como plantilla. Usa MIDI 0 o 1 con PPQ, primeros ocho compases en 4/4, semicorcheas, canales 1–4 para las voces, 5 para 808 y 10 para batería. Se conserva el primer tempo entre 40 y 240 BPM. La conversión simplifica acordes, notas largas, ritmos, velocidad y efectos. Los instrumentos vienen de la plantilla. Revisa la copia antes de tocar en directo.

## Compilar y comprobar

Usa la rama `simple` para el mezclador con onda fija y la etiqueta `v2.0.0-alpha.7` para reproducir la versión anterior. Windows con PowerShell, GBDK-2020, Python 3 con numpy y soundfile y .NET Framework 4.x. Define GBDK_ROOT con la ruta de GBDK y ejecuta build.ps1 y editor.ps1 desde la raíz. Los resultados se escriben en build. Para pruebas instala Node.js y crea tools/local.json con la propiedad binjgb apuntando a la carpeta local de binjgb.js y binjgb.wasm. Ejecuta node tests/emulate.cjs cgb main y repite con scope, covers, clipboard, patterncopy, bass, bass native, paint, repeatpaint, drumpaint, degrees, scales, transpose, conflict, unique, memory, dj, pair, link, fruit y visual. El caso slots fixture crea un guardado de prueba. Compila tests/Projects.cs con los cuatro archivos C# de la aplicación y /main:VerifyProjects. Ejecuta el verificador antes del caso import.

Esta alpha conserva 256 KiB de ROM. Las pruebas de hardware, la precarga de otra canción, la automatización de parámetros distintos del volumen y los bancos ampliados siguen pendientes.
