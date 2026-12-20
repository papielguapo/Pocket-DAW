# Pocket DAW 2.0 · Alpha 5

**[▶ Tocar en el móvil](https://papielguapo.github.io/Pocket-DAW/) · [Descargar el pack](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.5/Pocket-DAW-20-alpha5.zip) · [ROM para Game Boy](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.5/Pocket-DAW-20-alpha5.gb) · [Studio para Windows](https://github.com/papielguapo/Pocket-DAW/releases/download/v2.0.0-alpha.5/Pocket-DAW-Studio-20-A5.exe)**

Crea beats en Game Boy Color con dos pulsos, un canal de onda y uno de ruido. Dibuja notas, monta la canción en la Playlist y lánzala desde DJ Live. Puedes probar la misma ROM en el navegador sin preparar un cartucho.

[English](https://github.com/papielguapo/Pocket-DAW/blob/v2.0.0-alpha.5/EN.md) · [Galería](https://github.com/papielguapo/Pocket-DAW/blob/v2.0.0-alpha.5/Gallery.md) · [Cambios](https://github.com/papielguapo/Pocket-DAW/blob/v2.0.0-alpha.5/CHANGELOG.md) · [Código de la Alpha 5](https://github.com/papielguapo/Pocket-DAW/tree/v2.0.0-alpha.5) · [Versión 0.3](https://github.com/papielguapo/Pocket-DAW/releases/tag/v0.3.0)

## Piano Roll continuo

Mantén **A** y pulsa **→** en el paso 16. El cursor pasa al paso 1 del siguiente patrón y pinta ahí mismo. Con **A + ←** en el paso 1 vuelves al final del anterior. El número **PAT** de la barra superior indica qué patrón estás editando.

![Paso 16 de PAT01 y paso 1 de PAT02 con A pulsado](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/v2.0.0-alpha.5/previews/paint20.png)

| Gesto | Resultado |
|---|---|
| ← o → | Recorrer los pasos sin escribir. Al cruzar un borde cambia PAT. |
| A + ← o → | Pintar al desplazarte. Se conservan las notas que ya estaban en el camino. |
| A sobre una nota | Quitarla con un toque o mantener pulsado sin mover la cruceta para abrir sus propiedades. |
| B + ← o → | Cambiar de patrón manteniendo la columna en el piano melódico. |

Si ya existe una cadena, la cruceta sigue su orden. En un proyecto nuevo, **NEW BAR** indica que el siguiente patrón está libre. La primera nota válida lo enlaza. Pasar a un patrón ya ocupado no lo añade automáticamente a la Playlist. Hay ocho patrones independientes. Puedes reutilizarlos en cadenas de hasta 16 compases.

## Del primer beat al directo

![Rack, piano, escalas, mixer, conflictos WAV, clips, directo, Pocket Worm y memoria](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/v2.0.0-alpha.5/previews/overview20.png)

## [Abrir en Android o iPhone](https://papielguapo.github.io/Pocket-DAW/)

En Safari pulsa Compartir → Añadir a pantalla de inicio. En Chrome usa el menú → Instalar aplicación. Toca Start para activar el sonido. Los controles admiten combinaciones con dos dedos. La primera carga requiere conexión. Guarda en Project → Save y descarga el .sav desde Proyectos antes de cambiar de navegador o desinstalar. La memoria local puede borrarse. El botón de pausa congela la consola, mientras que Start controla la canción.

La app móvil usa [binjgb](https://github.com/binji/binjgb) compilado para GB Studio. Abre .gb y .sav, intercambia proyectos .pdaw, importa las primeras ocho frases de LSDj, exporta MIDI y cambia los seis samples base y el inicio. Descarga la ROM modificada para conservar los cambios de audio. Los archivos que abras se procesan en tu dispositivo.

## Cinco versiones instrumentales

![Plantillas](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/v2.0.0-alpha.5/previews/songs20.png)

New Project y Templates abren arreglos editables de 16 compases. Demo abre Mask Off. Cada versión se ha secuenciado para cuatro voces, con intro, variaciones y cierre. Los BPM indicados corresponden a estos arreglos. No incluyen grabaciones de los artistas.

| Estilo | Proyecto | Artista | BPM |
|---|---|---|---|
| Trap | Mask Off | Future | 150 |
| Drill | Dior | Pop Smoke | 142 |
| Reguetón | Despacito | Luis Fonsi y Daddy Yankee | 89 |
| Boom bap | N.Y. State of Mind | Nas | 84 |
| Chiptune | Montagem Coral | DJ Holanda, MC GW, MC TH y MC Cyclope | 133 |

## Conversor de canciones para Windows

- **LSDj → Pocket DAW**. Abre .lsdsng o un .sav LSDj de 128 KiB. Elige la memoria de trabajo o una canción de la lista. Indica la primera frase y exporta hasta ocho seguidas como .pdaw o como una ranura de un nuevo .sav.
- **Pocket DAW → LSDj**. Extrae una canción .pdaw y elige una plantilla .lsdsng propia con instrumentos Pulse, Wave y Noise. Recibirás un archivo nuevo con la secuencia adaptada. Revisa la asignación de instrumentos en LSDj.
- La conversión es experimental. Cambian octavas, duraciones y timbres. Se concatenan cadenas por voz y se omiten tablas, efectos, kits, cambios de tempo y rolls. El formato se ha contrastado con [libLSDJ](https://github.com/stijnfrishert/libLSDJ). Conserva siempre los originales.

## Primer beat

Pulsa **Start → New Project**. Prueba Mask Off a 150 BPM, Dior a 142 o Despacito a 89. Para empezar sin notas elige Empty. Haz una copia de tu .sav antes de probar esta alpha. La ROM usa MBC5 con batería y 128 KiB de SRAM.

1. En **Channel Rack** sube y baja para elegir Harmony, Melody, Wave o Drums. Izquierda y derecha cambian el foco entre el instrumento y su secuencia. A abre la selección. B vuelve. Start reproduce y detiene.
2. Pulsa y suelta Select para abrir la barra. Elige Rack, Browser, Piano, Mixer, Playlist o Project con izquierda y derecha. Arriba accede al tempo, modo y patrón. A alterna los campos. En Browser, mantén A para guardar un favorito por categoría y usa Select para recuperarlo.
3. En **Piano Roll** pulsa A en una celda libre para dibujar. Mantén A en una nota para editarla. La cruceta salta las filas oscuras cuando hay escala activa. Al avanzar después del paso 16 puedes encadenar el siguiente patrón. Los ocho patrones únicos admiten cadenas con repeticiones de hasta 16 compases.
4. Abre **Groove / Scale** desde el nombre del instrumento. En Scale o Key, izquierda y derecha ajustan la guía sin reescribir notas. Pulsa A antes de cambiar el valor si quieres adaptar las notas. En la ventana, izquierda y derecha eligen destino, Start reproduce la propuesta, B cancela y A aplica. Usa Edit Tools → Undo para revertir. Entre escalas de siete notas se conservan grados. En pentatónica, cromática o notas ajenas se busca la altura válida más cercana. El 808 del Rack conserva sus rolls. La ROM bloquea cambios fuera de rango.
5. En **Drums** abre Sample Rack o Noise Rack. Mantén A sobre un paso para sus propiedades. En WAV, mantén A en una casilla ocupada por otra fila para cancelar, acortar una nota anterior de Wave o reemplazar el evento. Dos golpes que empiezan juntos requieren Replace. Las muestras PCM no tienen detección automática de toda su cola.
6. En **Playlist** pulsa A para pintar y mantén A para las opciones. Make Unique copia el patrón a una ranura libre y cambia solo el clip seleccionado. Con el banco lleno se conserva el original. En Mixer usa izquierda y derecha para elegir tira, A para cambiar control y arriba o abajo para ajustar. Los medidores estiman actividad.
7. En **Project** elige Slot, Save o Open. Settings → Select muestra las cabeceras ocupadas y patrones con contenido. El perfil Live reduce animaciones. Studio las reactiva.

## Tres ejercicios

- **Trap**. Elige Minor y escribe un motivo con tónica, tercera menor y quinta. Deja espacio para un 808. Abre los hats de Noise y cambia Roll X a 3 en el paso anterior a la caja.
- **Drill**. Prueba Phrygian. Alterna la tónica con su segunda menor y reserva el final del compás para una respuesta del bajo. Haz única la última repetición y cambia el último golpe.
- **Reggaetón**. Empieza por la plantilla de 96 BPM. Silencia el bajo para escuchar el ritmo. Alterna dos patrones y deja un hueco en Wave para un golpe de percusión.

## Directo y Pocket Worm

En Project → DJ / Link, izquierda y derecha eligen patrón y A prepara o cancela. Abajo selecciona una voz y A la silencia. Mantén abajo y pulsa Select para alternar patrón y compás de Playlist. Mantén arriba y pulsa Select para cambiar la cuantización entre un compás, medio, un cuarto y el siguiente paso. Un cambio corto conserva la posición del pulso. Select solo abre Link.

Para dos consolas elige un único GB HOST y un GB FOLLOW con cable Game Link. Prepara el receptor antes de iniciar la maestra y lleva cada salida de audio al mezclador. MGB IN, LSDJ OUT y SYNC IN son modos separados. Las pruebas de emulación no verifican la latencia real, LSDj, GB-303 ni ArduinoBoy. La sincronización no transfiere proyectos.

En DJ Live pulsa ↑ ↑ ↓ ↓ ← → ← →. A pausa o reintenta. Select reinicia y alterna juego y visualizador automático sincronizado al secuenciador. El modo automático conserva el récord manual. B regresa al directo. Con reloj externo, mantén el reloj activo.

## Pocket DAW Studio · Windows

![Editor](https://raw.githubusercontent.com/papielguapo/Pocket-DAW/v2.0.0-alpha.5/previews/studio20.png)

Abre una ROM y elige una categoría y variante. Importa WAV, escucha y exporta una copia. El sonido Start también se usa al guardar y abrir. El paquete público contiene un kit sintetizado y una señal de arranque alternativa.

Elige una ranura del 1 al 17 y abre un guardado v9 para extraer .pdaw, restaurar a una copia o exportar MIDI. Un .pdaw incluye secuencia, parámetros y mezcla. Usa la misma ROM para conservar el timbre de los samples.

La importación toma una ranura v9 válida como plantilla. Usa MIDI 0 o 1 con PPQ, primeros ocho compases en 4/4, semicorcheas, canales 1–4 para las voces, 5 para 808 y 10 para batería. Se conserva el primer tempo entre 40 y 240 BPM. La conversión simplifica acordes, notas largas, ritmos, velocidad y efectos. Los instrumentos vienen de la plantilla. Revisa la copia antes de tocar en directo.

## Compilar y comprobar

La rama principal conserva el código de la 0.3. Para trabajar con la Alpha 5, descarga [su código fuente](https://github.com/papielguapo/Pocket-DAW/archive/refs/tags/v2.0.0-alpha.5.zip) o ejecuta `git switch --detach v2.0.0-alpha.5` tras descargar las etiquetas.

Windows con PowerShell, GBDK-2020, Python 3 con numpy y soundfile y .NET Framework 4.x. Define GBDK_ROOT con la ruta de GBDK y ejecuta build.ps1 y editor.ps1 desde la raíz. Los resultados se escriben en build. Para pruebas instala Node.js y crea tools/local.json con la propiedad binjgb apuntando a la carpeta local de binjgb.js y binjgb.wasm. Ejecuta node tests/emulate.cjs cgb main y repite con paint, repeatpaint, drumpaint, degrees, scales, transpose, conflict, unique, memory, dj, pair, link, fruit y visual. El caso slots fixture crea un guardado de prueba. Compila tests/Projects.cs con los cuatro archivos C# de la aplicación y /main:VerifyProjects. Ejecuta el verificador antes del caso import.

Esta alpha conserva 256 KiB de ROM. Las pruebas de hardware, la precarga de otra canción, la automatización de parámetros distintos del volumen y los bancos ampliados siguen pendientes.
