# Referencia de Aranya

Todas las órdenes de la librería, una por una. Si buscas cómo hacer algo concreto, mira antes
las [recetas](recetas.md).

- [Lo básico](#lo-básico)
- [Moverse](#moverse)
- [Posturas y gestos](#posturas-y-gestos)
- [Ajustes](#ajustes)
- [Descanso de los servos](#descanso-de-los-servos)
- [En milímetros](#en-milímetros)
- [Control total](#control-total)
- [Calibración](#calibración)
- [Cinemática suelta](#cinemática-suelta)
- [Nombres, ejes y ángulos](#nombres-ejes-y-ángulos)
- [Órdenes por el puerto serie](#órdenes-por-el-puerto-serie)

Todos los movimientos **esperan a terminar**: la siguiente línea de tu programa no empieza
hasta que el robot acaba.

## Lo básico

```cpp
#include <Aranya.h>
Aranya robot;

void setup() { robot.empezar(); }
void loop() {}
```

### `empezar()`

Lee la calibración guardada, enciende los servos pata a pata y pone el robot de pie.
Va siempre en `setup()`, antes de cualquier otra orden (menos `pines()`).

## Moverse

| Orden | Qué hace | Si no pones nada |
|-------|----------|------------------|
| `avanzar(pasos)` | Camina hacia delante | 1 paso |
| `retroceder(pasos)` | Camina hacia atrás | 1 paso |
| `lateralDerecha(pasos)` | Camina de lado a la derecha, sin girar | 1 paso |
| `lateralIzquierda(pasos)` | Camina de lado a la izquierda, sin girar | 1 paso |
| `girarIzquierda(grados)` | Gira sobre sí mismo | 90 grados |
| `girarDerecha(grados)` | Gira sobre sí mismo | 90 grados |

Un paso son las cuatro patas una vez, y avanza lo que diga `zancadas()` (25 mm al empezar).
Los giros se reparten solos en pasos de 20 grados como mucho.

```cpp
robot.avanzar(4);          // unos 10 cm
robot.girarDerecha(45);
```

## Posturas y gestos

| Orden | Qué hace |
|-------|----------|
| `levantarse()` | De pie, con los cuatro pies en su sitio de reposo |
| `sentarse()` | Baja hasta apoyar el cuerpo en el suelo |
| `saludar(veces)` | Levanta la pata delantera derecha y la mueve. 3 veces si no pones nada |

## Ajustes

Se quedan puestos hasta que los cambies o se reinicie el Arduino.

### `velocidad(mmPorSegundo)`

Velocidad de los pies, de 10 a 400. Al empezar, 120.

### `altura(mm)`

Altura del cuerpo sobre el suelo, de 20 a 90. Al empezar, 50. El robot se recoloca al momento.

### `zancadas(largo, levanta, aparta)`

Forma de andar, en milímetros. Al empezar: 25, 20 y 15.

| Parámetro | Qué es | Límites |
|-----------|--------|---------|
| `largo` | Lo que avanza en cada paso | 5 a 80 |
| `levanta` | Lo que sube el pie al darlo | 5 a 70 |
| `aparta` | Lo que se inclina el cuerpo lejos de la pata que va a levantar | 0 a 40 |

Pasos largos y poco `aparta` cargan más los servos cuando el robot queda sobre tres patas.

## Descanso de los servos

Los servos se calientan si aguantan el peso mucho rato.

### `esperar(ms)`

Como `delay(ms)`, pero vigila el tiempo: si el robot lleva más de `descanso()` segundos sin
moverse, se sienta y apaga los servos. Úsala siempre en vez de `delay()`.
Sin número (`esperar()`) solo hace la comprobación y vuelve.

### `descanso(segundos)`

Cuánto aguanta quieto antes de apagarse. Al empezar, 30. Con 0 no se apaga nunca.

### `soltar()`

Apaga los servos ya. Se encienden solos con la siguiente orden de movimiento.
Sienta antes al robot con `sentarse()` o se caerá de golpe.

## En milímetros

Los ejes son los del cuerpo: **x** a la derecha, **y** hacia delante, **z** hacia arriba.
`pie()` y `cuerpo()` solo apuntan el destino; el robot no se mueve hasta `mover()`.

### `pie(pata, x, y, z)`

Destino de un pie, contado desde su sitio de reposo (no desde donde está ahora).

### `cuerpo(x, y, z)`

Destino del cuerpo sin arrastrar los pies por el suelo. Cambia el destino de los cuatro pies,
así que si además quieres levantar uno, llama a `pie()` después.

### `mover()`

Lleva todos los pies a su destino a la vez y en línea recta. Devuelve `false` si alguno no
llega; en ese caso va lo más cerca que puede.

```cpp
robot.cuerpo(0, 0, -15);                    // agacharse 15 mm
robot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);  // y ese pie 20 mm adelante y 40 arriba
if (!robot.mover()) Serial.println("no llega");
```

### `caminar(adelante, derecha, giro, pasos)`

La marcha completa. Cada paso mueve el cuerpo `adelante` y `derecha` milímetros y lo gira
`giro` grados (positivo = a la izquierda). `avanzar()`, `girarIzquierda()` y las demás la usan
por dentro.

```cpp
robot.caminar(30, 0, 10, 4);  // 4 pasos de 30 mm curvando a la izquierda
```

### Para preguntar

| Orden | Devuelve |
|-------|----------|
| `reposo(pata)` | `Punto` con el sitio de reposo del pie, en ejes del cuerpo |
| `posicion(pata)` | `Punto` donde está el pie ahora |
| `angulos(pata)` | `Angulos` de la pata ahora (`.cadera`, `.muslo`, `.rodilla`) |
| `fueraDeAlcance()` | `true` si algún movimiento pidió algo imposible desde la última vez que preguntaste |

## Control total

### `articulacion(pata, cual, grados)`

Pone una articulación (`CADERA`, `MUSLO` o `RODILLA`) en ese ángulo al momento, sin ir poco a
poco. Lleva la calibración aplicada. Los ángulos están explicados
[más abajo](#nombres-ejes-y-ángulos).

### `referencia()`

Lleva las doce articulaciones a la pose de calibrar: tumbado, pies en los círculos de la plantilla.

### `anguloCalibrar(cual)`

Ángulo de `CADERA`, `MUSLO` o `RODILLA` en la pose de calibrar.

### `servo(n)`

El objeto `Servo` de Arduino tal cual, sin calibración ni límites.
`n = pata * 3 + articulacion`, de 0 a 11.

```cpp
robot.servo(DELANTERA_DERECHA * 3 + RODILLA).writeMicroseconds(1500);
```

### `pines(doce)`

Cambia los pines si tu cableado es otro. Hay que llamarla antes de `empezar()`.

```cpp
const uint8_t MIS_PINES[12] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, A0};
robot.pines(MIS_PINES);
robot.empezar();
```

## Calibración

Normalmente no se usan a mano: las usa el firmware de calibrar (`src/calibrar.cpp`).
`n` es el número de servo, de 0 a 11.

| Orden | Qué hace |
|-------|----------|
| `ajuste(n)` | Devuelve la corrección de ese servo, en grados |
| `ajustar(n, grados)` | Cambia la corrección y lleva el servo a su ángulo de calibrar |
| `invertido(n)` | `true` si ese servo gira al revés |
| `invertir(n)` | Cambia el sentido de ese servo |
| `guardarCalibracion()` | Guarda todo en la memoria del Arduino (EEPROM) |
| `borrarCalibracion()` | Lo deja todo a cero |

## Cinemática suelta

Funciones de `Cinematica.h`. No mueven nada, solo calculan.

| Función | Qué hace |
|---------|----------|
| `inversa(pata, pie, angulos)` | Calcula los ángulos para poner el pie en ese `Punto`. Devuelve `false` si no llega y entonces da los del punto más cercano |
| `directa(pata, angulos)` | Devuelve el `Punto` donde queda el pie con esos ángulos |
| `calibrar()` | Devuelve los `Angulos` de la pose de calibrar |

```cpp
Angulos a;
if (inversa(TRASERA_DERECHA, {90, -90, -50}, a)) Serial.println(a.rodilla);
```

Las medidas del robot son macros que se cambian en `platformio.ini`, por ejemplo
`build_flags = -DARANYA_MUSLO=60`:

| Macro | Valor | Qué mide |
|-------|-------|----------|
| `ARANYA_CADERA` | 27.5 | Del eje de la cadera al eje del muslo |
| `ARANYA_MUSLO` | 55 | Del eje del muslo al eje de la rodilla |
| `ARANYA_PIERNA` | 77.5 | Del eje de la rodilla a la punta del pie |
| `ARANYA_ALTURA_EJE` | 20 | Del suelo al eje del muslo con el cuerpo apoyado en el suelo |
| `ARANYA_EJE_X` | 35.5 | Del centro del cuerpo al eje de la cadera, hacia el lado |
| `ARANYA_EJE_Y` | 35 | Del centro del cuerpo al eje de la cadera, hacia delante |

## Nombres, ejes y ángulos

**Patas** (vistas desde arriba, en el sentido de las agujas del reloj):

| Nombre | Número | Pines cadera, muslo, rodilla |
|--------|--------|------------------------------|
| `DELANTERA_DERECHA` | 0 | 2, 3, 4 |
| `TRASERA_DERECHA` | 1 | 5, 6, 7 |
| `TRASERA_IZQUIERDA` | 2 | 8, 9, 10 |
| `DELANTERA_IZQUIERDA` | 3 | 11, 12, 13 |

**Articulaciones**, en grados:

| Nombre | Número | 0 grados | Positivo |
|--------|--------|----------|----------|
| `CADERA` | 0 | Pata en diagonal hacia fuera | Gira en antihorario vista desde arriba |
| `MUSLO` | 1 | Horizontal | Sube |
| `RODILLA` | 2 | Pierna en escuadra con el muslo | Se abre: el pie se aleja del cuerpo |

**Ejes**, en milímetros, con el origen en el centro del cuerpo: x a la derecha, y hacia
delante, z hacia arriba.

## Órdenes por el puerto serie

Con el firmware de calibrar subido (`pio run -e calibrar -t upload`) el robot obedece órdenes
de texto a 115200 baudios. Es lo que usa `herramientas/control.html`, y sirve para mandarlo
desde Python, una Raspberry Pi o lo que sea.

Cada orden es una línea: `#`, una letra y números separados por espacios.
El robot contesta siempre con una línea `E` cuando termina.

| Orden | Qué hace |
|-------|----------|
| `#M adelante derecha giro pasos` | `caminar()` |
| `#P` | `levantarse()` |
| `#S` | `sentarse()` |
| `#W` | `saludar()` |
| `#X` | `soltar()` |
| `#O` | `empezar()`: enciende los servos y se pone de pie |
| `#V mm` | `velocidad()` |
| `#H mm` | `altura()` |
| `#D segundos` | `descanso()` |
| `#Z levanta aparta` | Las dos últimas de `zancadas()` |
| `#J n grados` | `articulacion()` del servo `n` (0 a 11), de -90 a 90 grados |
| `#F pata x y z` | `pie()` y `mover()` |
| `#C x y z` | `cuerpo()` y `mover()` |
| `#A n grados` | `ajustar()` |
| `#I n` | `invertir()` |
| `#T n` | Prueba el servo: lo mueve 25 grados en positivo y vuelve |
| `#R` | `referencia()` |
| `#G` | `guardarCalibracion()` |
| `#B` | `borrarCalibracion()` |
| `#E` | No hace nada, solo contesta |

La respuesta es `E a0 a1 ... a11 bits fuera`: los doce ajustes, los servos invertidos (un bit
por servo) y un 1 si el último movimiento pidió algo fuera de alcance.
