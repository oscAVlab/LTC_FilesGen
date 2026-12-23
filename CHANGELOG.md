# Cambios

## 2026-12-23
- **App Mac v0.3**: se adapta a cualquier tamaño de ventana (escala y recoloca) sin interrumpir el timecode, y recuerda tamaño y posición. Icono propio, provisional.
- **App Mac v0.2**: pasa a llamarse **Generador LTC**. Tres partes: LTC > MTC, Generador de Archivos y **Set list** (nuevo), con temas de inicio H:M:S:F, lanzamiento, encadenado y presets `.oscpreset`.
- Marca: sólo la marca arriba, logotipo completo pequeño abajo a la derecha, modos paper y dark, Roboto incluida.
- Las salidas (audio, puerto MTC, LTC por audio) pasan a una barra común.
- Fix: una división por cero al colocar la página de archivos, que cerraría la app en Macs Intel.

## 2026-11-17
- **Web**: manual de marca osc[AV]lab V_2026 (logo oficial, paleta ink/paper/turquesa, Roboto + Roboto Mono). PR #1.
- **Web**: layout horizontal en desktop (3 columnas), 2 en tablet, apilado en móvil. PR #2.
- **Web**: nueva pestaña **LTC → MTC** (lector LTC por audio / generador → MTC regenerado por Web MIDI). Fix del generador en drop frame: los 2 primeros frames de cada bloque de 10 min salían mal codificados. PR #3.
- **App Mac osc[AV]lab LTC v0.1** (JUCE) en `app/`: LTC → MTC regenerado por CoreMIDI con timestamps, puerto virtual, generador con salida LTC y generador de archivos. Fixes en el lector web: fin de frame medio bit tarde, y un frame viejo que se colaba tras un corte. PR #4.
- Documentación: `docs/LTC-MTC-explicacion.md`, `docs/GUIA-web.md`, `app/README.md`.
