# Pocket DAW 0.3 · PAPIELGUAPO

Secuenciador de bolsillo para Game Boy y Game Boy Color. Cuatro pistas, ocho patrones de 16 pasos y siete canciones en SRAM. Incluye Sample Studio para personalizar los sonidos desde Windows.

[Descargar la ROM y Sample Studio](https://github.com/papielguapo/Pocket-DAW/releases/tag/v0.3.0)

![Piano con desplazamiento vertical](previews/emulated-keys.png)

## Tu primer patrón

Abre **pocket-daw.gb** en SameBoy. Pulsa Start para entrar y otra vez para escuchar o parar. En el rack elige PU1 o PU2 para pulsos, WAV para ondas y samples o NOI para ruido. Pulsa B para editar las notas o A para escoger sonido. Izquierda y derecha cambian de patrón.

En SameBoy para Windows la asignación habitual es **X = A**, **Z = B**, **Enter = Start**, **Retroceso = Select** y las flechas para la cruceta. Si tu configuración es distinta, consulta el menú de teclado.

| Inicio | Canales | Sonidos |
|---|---|---|
| ![Inicio](previews/emulated-start.png) | ![Rack](previews/emulated-rack.png) | ![Banco](previews/emulated-browser.png) |

## Piano roll

| Gesto | Resultado |
|---|---|
| Izquierda y derecha | Desplazar el cursor por los 16 pasos |
| Arriba y abajo | Recorrer semitonos. Al tocar el borde se desplaza la vista una fila |
| Mantener Select y usar arriba o abajo | Saltar una octava dentro de los límites |
| A o mantener A y moverse | Escribir una nota o pintar varias |
| B + arriba o abajo | Alargar o acortar la nota desde su inicio |
| B + A | Borrar el inicio de la nota |
| B + izquierda o derecha | Elegir patrón |
| B + Select | Abrir herramientas |
| Soltar B sin combinar | Volver al rack |

El teclado abarca C1–B8. Los pulsos nativos empiezan en C2. Para los graves de C1 utiliza WAV o 808. El cursor naranja señala la altura actual. Los contornos grises indican ataques de otras pistas melódicas. Cada pista es monofónica. Una nota nueva corta la anterior.

| 808 | Herramientas | Frase |
|---|---|---|
| ![808](previews/emulated-piano.png) | ![Edición](previews/emulated-tools.png) | ![Mover](previews/emulated-phrase.png) |

**Mover una frase.** Coloca el cursor al principio, abre B + Select y elige SELECT PHRASE. Desplázate hasta el último paso y confirma con A. Vuelve al menú y elige MOVE PHRASE. Ajusta la posición con izquierda y derecha y la altura con arriba y abajo. A aplica el cambio y B cancela. Para repetir la frase usa COPY PHRASE y PASTE PHRASE. Sin selección se copian los 16 pasos. El destino incluye los silencios.

**Patrones.** COPY PATTERN y PASTE PATTERN copian las cuatro pistas. DUPLICATE PAT usa el patrón siguiente, volviendo al primero después del octavo. Confirma si ya hay notas. UNDO y REDO conservan un cambio o gesto.

## Sonido y arreglo

En el selector de WAV elige DRAW YOUR WAVE. Recorre los 32 puntos con izquierda y derecha, cambia el nivel con arriba y abajo y escucha con A. Mantén A al moverte para extender el nivel. Select vuelve al piano. SOUND SETTINGS permite cambiar volumen, duty, decay y silencio.

| Onda | Instrumento | Playlist |
|---|---|---|
| ![Onda](previews/emulated-wave.png) | ![Ajustes](previews/emulated-instruments.png) | ![Arreglo](previews/emulated-song.png) |

Desde el rack pulsa Select para abrir SONG ARRANGE. Cada fila usa su propia secuencia de patrones. Elige la celda con la cruceta, cambia el patrón con B + izquierda/derecha y escribe con A. B + A deja el clip vacío. B + arriba/abajo ajusta la longitud de 1 a 16 posiciones. Pulsa Select otra vez y cambia MODE a SONG para reproducir el arreglo. LOOP repite un patrón.

## Proyectos

| Canción | Nombre | Confirmación |
|---|---|---|
| ![Proyectos](previews/emulated-project.png) | ![Nombre](previews/emulated-name.png) | ![Confirmar](previews/emulated-confirm.png) |

En PROJECT, detén la reproducción y elige SONG SLOT con izquierda/derecha. B + Select → NAME SONG abre el teclado de 11 caracteres. A escribe, el signo menor que borra, Start acepta y B cancela. El asterisco indica cambios. Guarda con SAVE SONG o abre con LOAD SONG. La confirmación empieza en cancelar. Pulsa abajo y A para aceptar. B + A sobre TRAP PRESET propone reemplazar el proyecto en memoria por una demo a 140 BPM.

La ROM abre automáticamente el primer espacio válido del slot 1 al arrancar. Lee formatos v2 y v3 y escribe v4. Conserva una copia del archivo .sav antes de actualizar. Los samples pertenecen a la ROM y los patrones a la partida.

## Sample Studio para Windows

![Editor nativo de Windows](previews/editor.png)

1. Ejecuta SampleStudio.exe en Windows con .NET Framework 4.x. Abre una ROM Pocket DAW 0.3.
2. Elige 808, snare, hi-hat, clap, perc, crash o el sonido compartido de Start, guardado y apertura. Para el 808 indica la frecuencia raíz del WAV antes de importarlo.
3. Importa un WAV mono o estéreo PCM de 8, 16, 24 o 32 bits o flotante de 32 bits. Se recortan los silencios de los extremos. Si supera el límite mostrado se pide confirmación.
4. Escucha el resultado CGB y exporta una copia con otro nombre. El programa comprueba la tabla PDAW0301 y recalcula la suma de la ROM. El archivo original se conserva.

La edición pública usa un kit sintético y un sonido de inicio original. El timbre cambia al convertir a 4 bits. CGB usa 4096 Hz con hasta cuatro voces PCM y DMG usa 2048 Hz con dos voces priorizadas. Comparten el canal WAV. La escucha del editor es una aproximación.

## Compilación y pruebas

Windows con PowerShell, GBDK-2020, Python 3, NumPy y SoundFile. Configura GBDK_ROOT con la carpeta que contiene bin/lcc.exe.

~~~powershell
python -m pip install numpy soundfile pillow
./build.ps1
./editor.ps1
python -m unittest discover -s tests
python tools/check_rom.py build/pocket-daw.gb
~~~

El kit está incluido. Para regenerarlo desde cero ejecuta python tools/make_kit.py antes de compilar. Para las pruebas opcionales con Node y binjgb crea tools/local.json con la clave binjgb apuntando a la carpeta con binjgb.js y binjgb.wasm. Ejecuta node tests/emulate.cjs y node tests/emulate.cjs dmg. Las capturas proceden de esos recorridos. Convierte los fotogramas con python tools/capture_sheet.py.

**Pendiente de prueba física.** Usa un cartucho compatible con MBC5, ROM de 64 KiB y SRAM de 8 KiB. En DMG y CGB comprueba el sonido de inicio, escucha el 808 sostenido y los agudos de hi-hat y crash, compara el tempo de TRAP PRESET y verifica que una canción de prueba se recupere tras apagar y volver a encender. Usa una partida de prueba.

![Piano en emulación DMG](previews/emulated-keys-dmg.png)
