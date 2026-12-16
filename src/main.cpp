// Tu programa. Subelo con: pio run -t upload
#include <Aranya.h>

Aranya robot;

void setup() {
  robot.empezar();  // se pone de pie
  robot.saludar();
}

void loop() {
  robot.avanzar(3);
  robot.girarIzquierda(90);
  robot.esperar(1000);  // como delay(), pero si pasa mucho rato quieta descansa los servos

  // Tambien puedes mover cada pie en milimetros (derecha, adelante, arriba):
  //   robot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);
  //   robot.mover();
  // o cada articulacion en grados:
  //   robot.articulacion(DELANTERA_IZQUIERDA, RODILLA, 30);
}
