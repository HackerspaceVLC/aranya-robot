#!/bin/sh
# Compila la libreria a WebAssembly para el simulador de la web. Hace falta zig (brew install zig).
# Hay que volver a lanzarlo cuando cambie la libreria: docs/aranya.wasm va en el repositorio.
set -e
cd "$(dirname "$0")/.."
zig c++ -target wasm32-wasi -mexec-model=reactor -Oz -fno-exceptions -fno-rtti -std=c++17 \
  -Itest/falso -Ilib/Aranya/src simulador/puente.cpp lib/Aranya/src/*.cpp \
  -Wl,--strip-all -o docs/aranya.wasm
wc -c docs/aranya.wasm
