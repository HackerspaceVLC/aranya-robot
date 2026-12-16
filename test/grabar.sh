#!/bin/sh
# Regenera docs/simulacion.json, lo que reproduce el simulador de la web, con la libreria de verdad.
# Hay que volver a lanzarlo cuando cambie la forma de andar.
set -e
cd "$(dirname "$0")/.."
mkdir -p .pio
c++ -std=c++17 -Wall -Itest/falso -Ilib/Aranya/src test/grabar.cpp lib/Aranya/src/*.cpp -o .pio/grabar
.pio/grabar > docs/simulacion.json
wc -c docs/simulacion.json
