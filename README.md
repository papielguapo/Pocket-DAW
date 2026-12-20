# Pocket DAW 2.0 Alpha 3 · PapiElGuapo

Un estudio de bolsillo para Game Boy Color con cuatro voces, secuenciador, Piano Roll, Playlist, mezcla y sincronización. Incluye Pocket DAW Studio para Windows.

[Descarga / Download](https://github.com/papielguapo/Pocket-DAW/releases/tag/v2.0.0-alpha.3) · [English guide](EN.md) · [Galería / Gallery](Gallery.md) · [Historial / Changes](CHANGELOG.md)

![Pocket DAW](previews/overview20.png)

## Primer beat

Pulsa **Start → New Project**. Prueba Trap a 140 BPM, Drill a 144 o Reggaeton a 96. Para empezar sin notas elige Empty. Haz una copia de tu .sav antes de probar esta alpha. La ROM usa MBC5 con batería y 128 KiB de SRAM.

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

![Editor](previews/studio20.png)

Abre una ROM y elige una categoría y variante. Importa WAV, escucha y exporta una copia. El sonido Start también se usa al guardar y abrir. El paquete público contiene un kit sintetizado y una señal de arranque alternativa.

Elige una ranura del 1 al 17 y abre un guardado v9 para extraer .pdaw, restaurar a una copia o exportar MIDI. Un .pdaw incluye secuencia, parámetros y mezcla. Usa la misma ROM para conservar el timbre de los samples.

La importación toma una ranura v9 válida como plantilla. Usa MIDI 0 o 1 con PPQ, primeros ocho compases en 4/4, semicorcheas, canales 1–4 para las voces, 5 para 808 y 10 para batería. Se conserva el primer tempo entre 40 y 240 BPM. La conversión simplifica acordes, notas largas, ritmos, velocidad y efectos. Los instrumentos vienen de la plantilla. Revisa la copia antes de tocar en directo.

## Compilar y comprobar

Windows con PowerShell, GBDK-2020, Python 3 con numpy y soundfile y .NET Framework 4.x. Define GBDK_ROOT con la ruta de GBDK y ejecuta build.ps1 y editor.ps1 desde la raíz. Los resultados se escriben en build. Para pruebas instala Node.js y crea tools/local.json con la propiedad binjgb apuntando a la carpeta local de binjgb.js y binjgb.wasm. Ejecuta node tests/emulate.cjs cgb main y repite con degrees, scales, transpose, conflict, unique, memory, dj, pair, link, fruit y visual. El caso slots fixture crea un guardado de prueba. Compila tests/Projects.cs con los tres archivos C# de la aplicación y /main:VerifyProjects. Ejecuta el verificador antes del caso import.

Esta alpha conserva 256 KiB de ROM. Las pruebas de hardware, la lectura de canciones LSDj, la precarga de otra canción, la automatización de parámetros distintos del volumen y los bancos ampliados siguen pendientes.
