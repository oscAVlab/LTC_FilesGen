# Generador LTC (app para Mac)

Hasta la v0.1 se llamaba «osc[AV]lab LTC». Tiene tres partes:

**LTC > MTC.** Lee LTC (SMPTE por audio) desde cualquier entrada de tu interfaz y saca MTC regenerado que Ableton Live sigue bien, como el conversor de una interfaz MOTU.

- Decodifica con precisión de muestra (biphase mark) y detecta solo el rate: 23.976, 24, 25, 29.97 DF/ND y 30.
- Reloj propio con PLL (admite varispeed) y freewheel si la señal se corta.
- Quarter Frames con marca de tiempo de CoreMIDI y un Full Frame al enganchar o saltar.
- También puede generar el timecode desde una hora de inicio.

**Generador de Archivos.** Los mismos WAV de LTC que la web (offset, duración, fps, DF/NDF, varios archivos).

**Set list.** Una lista de temas, cada uno con su hora de inicio en H:M:S:F, que se lanzan en directo.

- La duración es opcional. Con duración, el tema para al terminar o lanza el siguiente, en su muestra exacta. Sin duración, sigue hasta que lo pares.
- Al lanzar un tema queda preparado el siguiente. Teclas: Intro lanza el tema preparado, espacio pausa y sigue, flechas eligen, ⌘Z deshace y ⌘S guarda.
- Arrastra una fila por su número para cambiar el orden.
- El frame rate es uno para todo el set.
- Avisa si dos temas comparten timecode.
- Vuelve tal y como se dejó al cerrar, aunque no se haya guardado.

Las salidas son comunes a LTC > MTC y Set list: el puerto MIDI virtual «osc[AV]lab MTC» (no hace falta el IAC Driver) o cualquier interfaz MIDI, y opcionalmente LTC por una salida de audio.

## Ventana

La app se adapta al tamaño de la ventana. En ventanas grandes todo crece; en estrechas las columnas se apilan, los temas pasan a dos líneas, los presets se abren con un botón y las salidas se pliegan en una línea. Cambiar el tamaño no toca el timecode ni lo que se esté escribiendo. Recuerda el tamaño y el sitio al cerrar.

## Presets

Cada set guardado es un archivo `.oscpreset` (JSON) en `~/Library/Application Support/oscAVlab/Presets/ltc/`. Se pueden importar y exportar desde la app.

```json
{ "formato": "oscavlab.preset", "v": 1, "id": "<uuid>", "app": "ltc", "tipo": "setlist", "esquema": 1,
  "appVersion": "0.3", "nombre": "Festival", "rev": 1, "creado": "<ISO UTC>", "modificado": "<ISO UTC>",
  "etiquetas": [], "notas": "", "origen": null,
  "datos": { "fps": "25", "canciones": [
    { "id": "<uuid>", "nombre": "Intro", "inicio": "01:00:00:00", "duracion": "00:03:20", "alTerminar": "siguiente" } ] } }
```

`fps`: `23.976`, `24`, `25`, `29.97df`, `29.97nd` o `30`. `duracion`: `null` si no tiene final. `alTerminar`: `parar` o `siguiente`. `id` no cambia al renombrar, `rev` sube en cada guardado, «guardar como» crea otro `id` y apunta el anterior en `origen`. Las claves desconocidas se conservan y un `v` o `esquema` más nuevo se rechaza con aviso.

## Instalar / compilar

Requisitos (una vez): `xcode-select --install` y `brew install cmake`

```zsh
git clone https://github.com/oscAVlab/LTC_FilesGen.git "$HOME/_LAB/Devices/LTC generator/LTC_FilesGen"
zsh "$HOME/_LAB/Devices/LTC generator/LTC_FilesGen/app/mac/Compilar.command"
```

Para actualizar: `zsh "$HOME/_LAB/Devices/LTC generator/LTC_FilesGen/app/mac/Actualizar.command"`

## Ableton Live

1. En *Settings › Link, Tempo & MIDI*, elige el puerto «osc[AV]lab MTC» y pon **MIDI Sync Type = MIDI Timecode**.
2. En **MIDI Timecode Rate**, el rate que muestra la app (o *SMPTE All*).
3. En **MIDI Timecode Offset**, la hora del LTC que corresponde al compás 1.
4. Activa **EXT** en la barra de control.

## Pruebas del motor

```zsh
cmake -B build-tests -DLTC_APP=OFF -DLTC_TESTS=ON && cmake --build build-tests --target LtcTests && ./build-tests/LtcTests_artefacts/Release/LtcTests
```

Las pruebas cubren: ida y vuelta LTC en todas las rates, cruce de medianoche y de drop frame, intervalo y fase de los Quarter Frames, varispeed ±3 %, cortes de señal (freewheel / parada) la salida LTC del generador, el set list (cambio de tema, final, pausa, medianoche) y los presets.
