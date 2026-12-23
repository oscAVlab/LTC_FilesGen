#!/bin/zsh
# Generador LTC — traer la última versión de GitHub, compilar e instalar
set -e
cd "$(dirname "$0")/.."
osascript -e 'quit app "Generador LTC"' 2>/dev/null || true
osascript -e 'quit app "osc[AV]lab LTC"' 2>/dev/null || true
git pull
zsh mac/Compilar.command
