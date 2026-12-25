#!/bin/zsh
# Generador LTC — compilar e instalar en /Applications/osc[AV]lab
# Requisitos (una vez): xcode-select --install ; brew install cmake
set -e
cd "$(dirname "$0")/.."
echo "== Generador LTC: configurando (la primera vez descarga JUCE, 1-2 min) =="
cmake -B build -DCMAKE_BUILD_TYPE=Release
echo "== compilando =="
cmake --build build --config Release --target OscAVlabLTC -j "$(sysctl -n hw.ncpu)"
APP="build/OscAVlabLTC_artefacts/Release/Generador LTC.app"
DEST="/Applications/osc[AV]lab"
echo "== instalando en $DEST =="
mkdir -p "$DEST"
rm -rf "$DEST/Generador LTC.app"
ditto "$APP" "$DEST/Generador LTC.app"
# hasta la v0.1 la app se llamaba "osc[AV]lab LTC": se quita la vieja (los ajustes se conservan)
rm -rf "/Applications/osc[AV]lab LTC.app"
rm -rf "/Applications/Generador LTC.app"   # la copia suelta de antes
echo "Listo. Abriendo Generador LTC..."
open "$DEST/Generador LTC.app"
