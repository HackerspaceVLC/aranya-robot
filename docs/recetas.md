# Recetas de Aranya

Cómo hacer cosas concretas. Cada orden está explicada con detalle en la
[referencia](referencia.md).

- [Usar la librería en un proyecto nuevo](#usar-la-librería-en-un-proyecto-nuevo)
- [Mi primer programa](#mi-primer-programa)
- [Andar en cuadrado](#andar-en-cuadrado)
- [Ir más despacio o más rápido](#ir-más-despacio-o-más-rápido)
- [Dar pasos más largos o más cortos](#dar-pasos-más-largos-o-más-cortos)
- [Agacharse y estirarse](#agacharse-y-estirarse)
- [Bailar sin mover los pies](#bailar-sin-mover-los-pies)
- [Levantar una pata](#levantar-una-pata)
- [Andar en curva](#andar-en-curva)
- [Esperar sin quemar los servos](#esperar-sin-quemar-los-servos)
- [Que no se apague sola](#que-no-se-apague-sola)
- [Saber si un movimiento no llega](#saber-si-un-movimiento-no-llega)
- [Mover una sola articulación](#mover-una-sola-articulación)
- [Ver dónde están los pies](#ver-dónde-están-los-pies)
- [Mandarlo desde el ordenador](#mandarlo-desde-el-ordenador)
- [Tengo los servos en otros pines](#tengo-los-servos-en-otros-pines)
- [Mi robot tiene otras medidas](#mi-robot-tiene-otras-medidas)
- [Algo va mal](#algo-va-mal)

Todos los trozos de código van dentro de un programa como el de
[Mi primer programa](#mi-primer-programa), con `robot.empezar()` ya hecho.

## Usar la librería en un proyecto nuevo

Crea un proyecto de PlatformIO para Arduino Nano y añade la librería en `platformio.ini`:

```ini
[env:nano]
platform = atmelavr
framework = arduino
board = nanoatmega328
monitor_speed = 115200
lib_deps = https://github.com/HackerspaceVLC/aranya-robot.git
```

PlatformIO la descarga sola la primera vez que compilas. Si al subir da error de
sincronización, tu Nano tiene el arranque nuevo: cambia `board` a `nanoatmega328new`.

El robot tiene que estar calibrado antes (una sola vez, se guarda en el Arduino): está
explicado en el [README](../README.md#primero-calibrar).

## Mi primer programa

En `src/main.cpp`:

```cpp
#include <Aranya.h>

Aranya robot;

void setup() {
  robot.empezar();  // se pone de pie
  robot.saludar();
}

void loop() {
  robot.esperar();
}
```

Se sube con `pio run -t upload`.

## Andar en cuadrado

```cpp
for (int lado = 0; lado < 4; lado++) {
  robot.avanzar(4);
  robot.girarIzquierda(90);
}
```

## Ir más despacio o más rápido

```cpp
robot.velocidad(60);   // la mitad de lo normal
robot.avanzar(2);
robot.velocidad(200);  // rápido; los servos sufren más
robot.avanzar(2);
```

## Dar pasos más largos o más cortos

```cpp
robot.zancadas(15, 20, 15);  // pasitos de 15 mm
robot.avanzar(3);
robot.zancadas(40, 25, 20);  // zancadas de 40 mm, levantando más el pie y apartándose más
robot.avanzar(3);
```

Los tres números son el largo del paso, lo que sube el pie y lo que se aparta el cuerpo de la
pata que levanta. Si con pasos largos el robot se vence hacia la pata levantada, sube el tercero.

## Agacharse y estirarse

```cpp
robot.altura(30);  // agachado
robot.esperar(1000);
robot.altura(70);  // estirado
robot.esperar(1000);
robot.altura(50);  // normal
```

Camina a la altura que le dejes puesta.

## Bailar sin mover los pies

`cuerpo(derecha, adelante, arriba)` mueve el cuerpo y deja los pies donde están.

```cpp
for (int i = 0; i < 4; i++) {
  robot.cuerpo(20, 0, 0);   // a la derecha
  robot.mover();
  robot.cuerpo(-20, 0, 0);  // a la izquierda
  robot.mover();
}
robot.levantarse();         // vuelve al centro
```

## Levantar una pata

Antes hay que apartar el peso de esa pata, o el robot se cae hacia ella.

```cpp
robot.cuerpo(15, -15, 0);                   // el cuerpo atrás a la derecha...
robot.mover();
robot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);  // ...y la delantera izquierda 20 mm adelante y 40 arriba
robot.mover();
robot.esperar(1000);
robot.pie(DELANTERA_IZQUIERDA, -15, 15, 0); // el pie al suelo donde estaba
robot.mover();
robot.levantarse();
```

`pie()` cuenta desde el sitio de reposo de ese pie, no desde donde está ahora.

## Andar en curva

```cpp
robot.caminar(25, 0, 10, 6);  // 6 pasos de 25 mm girando 10 grados a la izquierda en cada uno
robot.caminar(20, 20, 0, 4);  // 4 pasos en diagonal, adelante y a la derecha
```

## Esperar sin quemar los servos

Usa `robot.esperar(ms)` en vez de `delay(ms)`. Hace lo mismo, pero si el robot lleva 30
segundos sin moverse se sienta y apaga los servos. Con la siguiente orden se encienden solos.

```cpp
robot.avanzar(2);
robot.esperar(60000);  // a los 30 segundos se sienta y descansa
robot.avanzar(2);      // se levanta y sigue
```

Si tu `loop()` no espera nada, pon igualmente un `robot.esperar();` para que pueda descansar.

## Que no se apague sola

```cpp
robot.descanso(0);    // nunca
robot.descanso(120);  // o a los dos minutos
```

Para apagarla tú cuando quieras:

```cpp
robot.sentarse();
robot.soltar();
```

## Saber si un movimiento no llega

```cpp
robot.pie(TRASERA_DERECHA, 80, 0, 0);
if (!robot.mover()) Serial.println("ese pie no llega tan lejos");
```

Después de caminar se pregunta con `fueraDeAlcance()`:

```cpp
robot.caminar(60, 0, 0, 2);
if (robot.fueraDeAlcance()) Serial.println("pasos demasiado largos");
```

## Mover una sola articulación

```cpp
robot.articulacion(DELANTERA_DERECHA, RODILLA, 30);  // abre esa rodilla 30 grados
robot.articulacion(DELANTERA_DERECHA, CADERA, -20);  // gira esa cadera 20 grados en horario
```

Va al momento, sin frenar, y no comprueba si el robot se cae. Qué significa cada ángulo está
en la [referencia](referencia.md#nombres-ejes-y-ángulos). Para volver a controlarlo en
milímetros llama a `robot.levantarse()`.

## Ver dónde están los pies

```cpp
Serial.begin(115200);
for (int pata = 0; pata < 4; pata++) {
  Punto p = robot.posicion(pata);
  Angulos a = robot.angulos(pata);
  Serial.print(p.x); Serial.print(' ');
  Serial.print(p.y); Serial.print(' ');
  Serial.print(p.z); Serial.print("   ");
  Serial.print(a.cadera); Serial.print(' ');
  Serial.print(a.muslo); Serial.print(' ');
  Serial.println(a.rodilla);
}
```

Se ve con `pio device monitor`.

## Mandarlo desde el ordenador

Sube el firmware de control (desde este repositorio): `pio run -e calibrar -t upload`.

- **Con botones:** abre la [web de control](https://hackerspacevlc.github.io/aranya-robot/herramientas/control.html) en Chrome, Edge o Vivaldi y pulsa Conectar.
- **Con un programa:** manda líneas de texto por el puerto serie a 115200 baudios. La lista
  completa está en la [referencia](referencia.md#órdenes-por-el-puerto-serie).

```python
import serial  # pip install pyserial

robot = serial.Serial("/dev/cu.wchusbserial1130", 115200, timeout=30)
robot.write(b"#P\n")          # levantarse
print(robot.readline())       # contesta cuando termina
robot.write(b"#M 25 0 0 2\n") # dos pasos adelante
print(robot.readline())
```

Solo un programa puede usar el puerto a la vez: cierra la página o el monitor antes de subir.

## Tengo los servos en otros pines

Doce pines en este orden: cadera, muslo y rodilla de la pata delantera derecha, luego trasera
derecha, trasera izquierda y delantera izquierda.

```cpp
const uint8_t MIS_PINES[12] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, A0};

void setup() {
  robot.pines(MIS_PINES);  // antes de empezar()
  robot.empezar();
}
```

## Mi robot tiene otras medidas

Mide de eje a eje y ponlas en `platformio.ini`. Las que no pongas se quedan como están.

```ini
build_flags =
  -DARANYA_CADERA=30
  -DARANYA_MUSLO=60
  -DARANYA_PIERNA=80
```

La lista entera está en la [referencia](referencia.md#cinemática-suelta). Si cambias
`ARANYA_CADERA` o `ARANYA_MUSLO`, los círculos de la plantilla de calibrar ya no valen.

## Algo va mal

| Qué pasa | Qué mirar |
|----------|-----------|
| No sube el programa | Cierra el monitor y la página de control. Si sigue, cambia `board` a `nanoatmega328new` |
| No se mueve ningún servo | Los servos necesitan su propia alimentación de 5 V y unos 3 A, con la masa unida a la del Arduino |
| El Arduino se reinicia al moverse | Lo mismo: la alimentación se queda corta |
| Se pone de pie torcido | Falta calibrar, o se movió algún brazo de servo. Repite la calibración |
| Un servo zumba estando quieto | Está cerca de su tope o cargando peso. Mira su ajuste en la página de control: si pasa de 45 grados, desatornilla el brazo y encájalo más centrado |
| Resbala y avanza poco | Pon goma en las puntas de los pies o prueba en una superficie que agarre |
| Se vence hacia la pata que levanta | Sube el tercer número de `zancadas()` o da pasos más cortos |
| Se apaga sola | Es el descanso de 30 segundos. Se cambia con `descanso()` |
| La página dice que el Arduino no contesta | Tiene que estar subido el firmware de control: `pio run -e calibrar -t upload` |
