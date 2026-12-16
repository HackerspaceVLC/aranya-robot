# Aranya

Robot cuadrúpedo de 12 servos (3 por pata) con Arduino Nano, y su librería de PlatformIO:
órdenes sencillas en español, cinemática inversa y calibración.

**Web de calibración y control: <https://aranya.hackvlc.es>**

```cpp
#include <Aranya.h>
Aranya robot;

void setup() { robot.empezar(); }

void loop() {
  robot.avanzar(3);
  robot.girarIzquierda(90);
  robot.saludar();
  robot.esperar(2000);
}
```

## Documentación

- **[El robot](docs/robot.md):** qué hace falta, cableado, cómo calibrarlo y medidas.
- **[Recetas](docs/recetas.md):** cómo hacer cosas concretas (andar en cuadrado, levantar una pata, mandarlo desde el ordenador...) y qué mirar si algo va mal.
- **[Referencia](docs/referencia.md):** todas las órdenes una por una, los ejes, los ángulos y las órdenes por el puerto serie.
- Las cabeceras `lib/Aranya/src/Aranya.h` y `Cinematica.h` llevan la misma información en comentarios: el editor la enseña al pasar el ratón por una orden.

## Usarla en tu proyecto

En el `platformio.ini` de un proyecto para Arduino Nano:

```ini
lib_deps = https://github.com/HackerspaceVLC/aranya-robot.git
```

## En este repositorio

| Carpeta | Qué hay |
|---------|---------|
| `lib/Aranya/src` | La librería |
| `src/main.cpp` | Programa de ejemplo. Se sube con `pio run -t upload` |
| `src/calibrar.cpp` | Firmware de control, el que usa la web. Se sube con `pio run -e calibrar -t upload` |
| `docs` | La web de control (`index.html`), la documentación y la plantilla de calibrar |
| `calibraciones` | Calibración del robot del Hackerspace, para importarla desde la web |
| `scripts` | Generador de la plantilla de calibrar |
| `test` | Pruebas en el ordenador, sin robot: `sh test/probar.sh` |

Si un programa no sube, cambia `board` a `nanoatmega328new` en `platformio.ini`.

La web de control, el firmware de control ya compilado y la plantilla de calibrar también se
descargan de las [releases](https://github.com/HackerspaceVLC/aranya-robot/releases/latest).
