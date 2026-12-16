# Aranya

Robot cuadrúpedo de 12 servos (3 por pata) con Arduino Nano, programado con PlatformIO.

## Documentación

- **[Recetas](docs/recetas.md):** cómo hacer cosas concretas (andar en cuadrado, levantar una pata, mandarlo desde el ordenador...) y qué mirar si algo va mal.
- **[Referencia](docs/referencia.md):** todas las órdenes una por una, los ejes, los ángulos y las órdenes por el puerto serie.
- Las cabeceras `lib/Aranya/src/Aranya.h` y `Cinematica.h` llevan la misma información en comentarios: el editor la enseña al pasar el ratón por una orden.

## Usarla en tu proyecto

En el `platformio.ini` de un proyecto para Arduino Nano:

```ini
lib_deps = https://github.com/HackerspaceVLC/aranya-robot.git
```

## Web de calibración y control

**<https://hackerspacevlc.github.io/aranya-robot/herramientas/control.html>**

Se abre con Chrome, Edge o Vivaldi, sin instalar nada: calibra con deslizadores, mueve el robot,
ajusta la forma de andar y deja mover cada articulación en grados y cada pie en milímetros.
El Arduino tiene que tener subido el firmware de control (`pio run -e calibrar -t upload`).

La misma página, el firmware de control ya compilado y la plantilla de calibrar también se
descargan de las [releases](https://github.com/HackerspaceVLC/aranya-robot/releases/latest).

## Cableado

Pines 2 a 13, visto desde arriba en el sentido de las agujas del reloj y de dentro hacia fuera:

| Pata | Cadera | Muslo | Rodilla |
|------|--------|-------|---------|
| Delantera derecha | 2 | 3 | 4 |
| Trasera derecha | 5 | 6 | 7 |
| Trasera izquierda | 8 | 9 | 10 |
| Delantera izquierda | 11 | 12 | 13 |

Los servos necesitan su propia alimentación de 5 V (unos 3 A): el Nano solo no puede con los doce.

## Primero, calibrar

Solo hace falta una vez; se guarda en la memoria del Arduino.

```
pio run -e calibrar -t upload
pio device monitor
```

Imprime `docs/calibracion-a4.pdf` al 100 % y comprueba que la barra mide 50 mm (si la impresora
la encoge, `python3 scripts/plantilla.py 47` la regenera agrandada, donde 47 es lo que midió).
Tumba el robot encima, con el cuerpo apoyado en su contorno. Esa es la **pose de calibrar**:
cada pata sobre su diagonal y cada pie tocando el suelo en el centro de su círculo.

Con `a`/`d` eliges servo (se menea), con `w`/`s` lo corriges, con `t` pruebas hacia dónde gira
(la cadera en antihorario vista desde arriba, el muslo sube, la rodilla se abre) y con `i` lo
inviertes si va al revés. `g` guarda.

Más cómodo: abre la [web de calibración y control](https://hackerspacevlc.github.io/aranya-robot/herramientas/control.html) con ese mismo firmware subido y pulsa
Conectar. La página y `pio` no pueden usar el puerto a la vez: cierra la pestaña antes de subir
un programa.

Los botones Exportar e Importar de la web bajan la calibración a un archivo `.json` y la
recuperan (después de importar hay que pulsar Guardar). La del robot del Hackerspace está en
`calibraciones/hackerspace-1.json`; cada robot tiene la suya.

Si un servo queda a más de unos 45 grados de ajuste, mejor desatornilla su brazo y encájalo más
cerca: cerca de sus topes el servo zumba y le falta recorrido.

## Programar

Tu programa está en `src/main.cpp` y se sube con `pio run -t upload`.
Si no sube, cambia `board` a `nanoatmega328new` en `platformio.ini`.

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

**Sencillo:** `avanzar(pasos)`, `retroceder(pasos)`, `lateralDerecha(pasos)`, `lateralIzquierda(pasos)`,
`girarIzquierda(grados)`, `girarDerecha(grados)`, `levantarse()`, `sentarse()`, `saludar()`,
`velocidad(mm por segundo)`, `altura(mm)`, `zancadas(largo, levanta, aparta)`, `soltar()`.
Usa `esperar(ms)` en vez de `delay(ms)`: tras 30 segundos quieta se sienta y apaga los servos
para que no se calienten (`descanso(segundos)` lo cambia).

**En milímetros** (derecha, adelante, arriba). La cinemática inversa calcula los ángulos:

```cpp
robot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);  // ese pie 20 mm adelante y 40 arriba de su reposo
robot.cuerpo(0, 0, -15);                    // o el cuerpo 15 mm abajo, sin mover los pies
robot.mover();                              // todos a la vez; false si alguno no llega
robot.caminar(30, 0, 10, 4);                // 4 pasos de 30 mm girando 10 grados a la izquierda
```

**Control total:** `articulacion(pata, CADERA | MUSLO | RODILLA, grados)` mueve un servo con la
calibración aplicada; `servo(n)` da el `Servo` tal cual; `pines(...)` cambia el cableado;
`inversa()` y `directa()` son la cinemática suelta. Todo está explicado en la
[referencia](docs/referencia.md).

## Medidas

En `Cinematica.h`, de eje a eje: cadera 27,5 mm, muslo 55, pierna 77,5, y los ejes de las caderas
a 35,5 y 35 mm del centro, y el eje del muslo a 20 mm del suelo con el cuerpo apoyado. Salen de las piezas impresas; si tu robot es distinto se cambian con
`build_flags = -DARANYA_MUSLO=60`.

## Probar sin robot

`sh test/probar.sh` comprueba en el ordenador la cinemática y que al caminar, girar y saludar
los pies llegan, ningún servo se sale de su recorrido y el peso queda sobre las patas apoyadas.
