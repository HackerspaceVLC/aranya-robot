# El robot Aranya

Aranya es un robot cuadrúpedo impreso en 3D (el [Quadrupedal Spider Robot](https://makerworld.com/es/models/1468666-quadrupedal-spider-robot) de MakerWorld): cuatro patas con tres servos cada una (cadera,
muslo y rodilla) y un Arduino Nano. Se programa con PlatformIO y la librería `Aranya`, que tiene
órdenes sencillas (`avanzar`, `girarIzquierda`, `saludar`) y también control en milímetros y
en grados.

## Qué hace falta

- El robot montado, con 12 servos de 9 g y un Arduino Nano.
- Una alimentación de 5 V y unos 3 A para los servos, con la masa unida a la del Arduino.
  El Nano solo no puede con los doce.
- Un ordenador con [PlatformIO](https://platformio.org) y un navegador Chrome, Edge o Vivaldi.

## Cableado

Pines 2 a 13, visto desde arriba en el sentido de las agujas del reloj y de dentro hacia fuera:

| Pata | Cadera | Muslo | Rodilla |
|------|--------|-------|---------|
| Delantera derecha | 2 | 3 | 4 |
| Trasera derecha | 5 | 6 | 7 |
| Trasera izquierda | 8 | 9 | 10 |
| Delantera izquierda | 11 | 12 | 13 |

Si tu cableado es otro, se cambia con [`pines()`](recetas.md#tengo-los-servos-en-otros-pines).

## Calibrar

Cada servo queda montado un poco distinto, así que el robot tiene que aprender dónde está cada
uno. Solo hace falta una vez: se guarda en la memoria del Arduino.

1. **Sube el firmware de control.** Desde el repositorio: `pio run -e calibrar -t upload`.
   También está ya compilado en las
   [releases](https://github.com/HackerspaceVLC/aranya-robot/releases/latest).
2. **Imprime la [plantilla](calibracion-a4.pdf)** al 100 % y comprueba con una regla que la
   barra mide 50 mm. Si la impresora la encoge, `python3 scripts/plantilla.py 47` la regenera
   agrandada, donde 47 es lo que midió la barra.
   ![Plantilla de calibrar: contorno del cuerpo, diagonales y un círculo para cada pie](calibracion-a4.svg)
3. **Tumba el robot encima**, con el cuerpo apoyado en su contorno.
4. **Abre la [web de control](control.html)** y pulsa Conectar.
5. **Corrige cada servo** con su deslizador hasta que cada pata siga su diagonal y cada pie
   toque el suelo en el centro de su círculo. Esa es la **pose de calibrar**.
6. **Pulsa Probar** en cada articulación: la cadera debe girar en antihorario vista desde
   arriba, el muslo subir y la rodilla abrirse. Si alguna va al revés, marca Invertido.
7. **Pulsa Guardar.**

Si un servo necesita más de unos 45 grados de ajuste, mejor desatornilla su brazo y encájalo
más centrado: cerca de sus topes el servo zumba y le falta recorrido.

Los botones Exportar e Importar bajan la calibración a un archivo `.json` y la recuperan
(después de importar hay que pulsar Guardar). Cada robot tiene la suya.

La página y `pio` no pueden usar el puerto a la vez: desconecta o cierra la pestaña antes de
subir un programa.

Sin navegador también se puede, con `pio device monitor`: `a`/`d` eligen servo (se menea),
`w`/`s` lo corrigen, `t` prueba hacia dónde gira, `i` lo invierte y `g` guarda.

## Programar

Crea un proyecto de PlatformIO para Arduino Nano y añade la librería en `platformio.ini`:

```ini
lib_deps = https://github.com/HackerspaceVLC/aranya-robot.git
```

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

Hay tres niveles, de más fácil a control total:

1. **Sencillo:** `avanzar()`, `retroceder()`, `lateralDerecha()`, `girarIzquierda()`,
   `saludar()`, `altura()`, `velocidad()`...
2. **En milímetros:** `pie()` y `cuerpo()` dicen dónde va cada cosa y `mover()` lo hace. La
   cinemática inversa calcula los ángulos.
3. **Control total:** `articulacion()` en grados y `servo()` directo.

En el [simulador](simulador.md) se ve lo que hace cada orden, en las [recetas](recetas.md) está cómo hacer cosas concretas y en la
[referencia](referencia.md) todas las órdenes una por una.

## Medidas

De eje a eje, en milímetros:

| Qué | Medida |
|-----|--------|
| Cadera (del eje de la cadera al del muslo) | 27,5 |
| Muslo (del eje del muslo al de la rodilla) | 55 |
| Pierna (del eje de la rodilla a la punta del pie) | 77,5 |
| Del centro del cuerpo al eje de cada cadera | 35,5 al lado y 35 adelante |
| Del suelo al eje del muslo con el cuerpo apoyado | 20 |

Si tu robot es distinto, [se cambian sin tocar la librería](recetas.md#mi-robot-tiene-otras-medidas).

## Créditos

- **Diseño 3D del robot:** [Quadrupedal Spider Robot](https://makerworld.com/es/models/1468666-quadrupedal-spider-robot), publicado en MakerWorld. Las piezas no están en este repositorio: se descargan de allí.
- **Librería, web de control y documentación:** [Hackerspace Valencia](https://hackvlc.es).
