#!/bin/sh
# Prueba la libreria en el ordenador, sin robot
set -e
cd "$(dirname "$0")/.."
mkdir -p .pio
c++ -std=c++17 -Wall -Itest/falso -Ilib/Aranya/src test/prueba.cpp lib/Aranya/src/*.cpp -o .pio/prueba
.pio/prueba
