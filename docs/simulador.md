# Simulador

Escribe código para el robot y mira lo que haría, sin tenerlo delante. Elige un ejemplo o cambia
el código y pulsa **Ejecutar** (o Ctrl + Intro).

<div id="simulador"></div>

Arrastra el dibujo, o usa las flechas, para girar la vista.

## Cómo leer el dibujo

- La **flecha azul** del cuerpo señala hacia delante.
- Los **círculos** del suelo marcan los pies apoyados y la zona sombreada entre ellos es donde
  puede estar el peso.
- El **punto** es el peso del robot. Si se sale de la zona sombreada, todo se pone rojo: ahí el
  robot de verdad se caería. Prueba el ejemplo "Se cae".
- Cuando los servos se apagan (tras `soltar()` o un rato quieto) el cuerpo se oscurece.

## Qué código entiende

Lo mismo que escribirías en `setup()` y `loop()`: órdenes del robot, variables, `for`, `while`,
`if`, funciones propias, `delay()`, `millis()` y `Serial.println()`, cuyo texto sale debajo del dibujo.

- **Un trozo suelto** empieza con el robot ya de pie, como si `robot.empezar()` estuviera hecho.
- **Un programa entero**, con `setup()` y `loop()`, empieza con el robot tumbado, y `loop()` se
  repite unos 20 segundos.

En las [recetas](recetas.md) y la [referencia](referencia.md), los trozos de código tienen un
botón **Simular** que los abre aquí mismo para probarlos y cambiarlos.

## Qué tiene de verdad y qué no

Los movimientos no son un dibujo hecho a mano: los calcula la misma librería que lleva el robot,
compilada para el navegador, así que lo que ves es lo que el Arduino mandaría a los servos.
También es real que los servos no giran al instante y que el robot se sienta y se apaga tras
30 segundos quieto.

Lo que el simulador no sabe es lo que pasa en el mundo: que los pies resbalen, que un servo no
pueda con el peso o que la calibración no sea perfecta.

<script type="module">
  import { montar } from './simulador.js?v={{ site.time | date: "%s" }}';
  montar(document.getElementById('simulador'), '', { ejemplos: true });
</script>
