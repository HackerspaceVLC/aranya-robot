// Demo: un poco de todo, en bucle. Subela con: pio run -e demo -t upload
#include <Aranya.h>

Aranya robot;

void setup() {
  robot.empezar();
  robot.descanso(0);  // en la demo no se duerme
}

void loop() {
  robot.saludar();

  for (uint8_t i = 0; i < 2; i++) {  // baile: el cuerpo en circulo sin mover los pies
    robot.cuerpo(20, 0, 0);
    robot.mover();
    robot.cuerpo(0, 20, 0);
    robot.mover();
    robot.cuerpo(-20, 0, 0);
    robot.mover();
    robot.cuerpo(0, -20, 0);
    robot.mover();
  }
  robot.levantarse();

  for (uint8_t i = 0; i < 2; i++) {  // flexiones
    robot.cuerpo(0, 0, -20);
    robot.mover();
    robot.cuerpo(0, 0, 15);
    robot.mover();
  }
  robot.levantarse();

  robot.avanzar(3);
  robot.girarIzquierda(90);
  robot.lateralDerecha(2);
  robot.girarDerecha(90);
  robot.retroceder(3);

  robot.sentarse();
  robot.soltar();
  delay(3000);
  robot.levantarse();
}
