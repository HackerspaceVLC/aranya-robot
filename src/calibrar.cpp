// Calibrador. Subelo con: pio run -e calibrar -t upload   y abre: pio device monitor
//
// Pon el robot tumbado sobre docs/calibracion-a4.pdf, con el cuerpo apoyado en su contorno.
// Corrige servo a servo hasta que cada pata siga su diagonal y cada pie toque el suelo en el
// centro de su circulo, y guarda. Se queda en la memoria del Arduino.
#include <Aranya.h>

Aranya robot;
uint8_t n = 0;  // servo elegido

const char* const PATAS[] = {"delantera derecha", "trasera derecha", "trasera izquierda",
                             "delantera izquierda"};
const char* const PARTES[] = {"cadera", "muslo", "rodilla"};
const char* const DEBE[] = {"girar en antihorario visto desde arriba", "subir",
                            "abrirse: el pie se aleja del cuerpo"};

// Mueve una articulacion tantos grados desde la pose de calibrar
void mover(uint8_t cual, float grados) {
  robot.articulacion(cual / 3, cual % 3, Aranya::anguloCalibrar(cual % 3) + grados);
}

void ayuda() {
  Serial.println(F("\na/d  servo anterior / siguiente"));
  Serial.println(F("w/s  ajuste +1 / -1 grado     W/S  +5 / -5"));
  Serial.println(F("t    probar el sentido        i    invertir el sentido"));
  Serial.println(F("g    guardar                  b    borrar la calibracion"));
}

void estado() {
  Serial.print(F("Pin "));
  Serial.print(n + 2);
  Serial.print(F(": "));
  Serial.print(PARTES[n % 3]);
  Serial.print(' ');
  Serial.print(PATAS[n / 3]);
  Serial.print(F("  ajuste "));
  Serial.print(robot.ajuste(n));
  Serial.println(robot.invertido(n) ? F("  invertido") : F(""));
}

void elegir(uint8_t cual) {
  n = cual;
  // Un meneo para ver cual es
  mover(n, 8);
  delay(150);
  mover(n, 0);
  estado();
}

void probar(uint8_t cual) {
  mover(cual, 25);
  delay(1200);
  mover(cual, 0);
}

// Ordenes de la interfaz grafica (docs/control.html, en https://aranya.hackvlc.es/control): una linea "#letra numeros".
// Responde siempre con el estado: "E", los 12 ajustes, los servos invertidos en bits
// y un 1 si la orden pidio algo que el robot no alcanza.
void orden() {
  char linea[32];
  linea[Serial.readBytesUntil('\n', linea, sizeof linea - 1)] = 0;
  int v[4] = {0, 0, 0, 0};
  char* resto = linea + 1;
  for (int& x : v) x = strtol(resto, &resto, 10);
  uint8_t cual = constrain(v[0], 0, 11), pata = cual % 4;
  switch (linea[0]) {
    // Calibracion
    case 'A': robot.ajustar(cual, constrain(v[1], -90, 90)); break;
    case 'I':
      robot.invertir(cual);
      mover(cual, 0);
      break;
    case 'T': probar(cual); break;
    case 'R': robot.referencia(); break;
    case 'G': robot.guardarCalibracion(); break;
    case 'B':
      robot.borrarCalibracion();
      robot.referencia();
      break;
    // Movimientos
    case 'M': robot.caminar(v[0], v[1], v[2], constrain(v[3], 1, 20)); break;
    case 'P': robot.levantarse(); break;
    case 'S': robot.sentarse(); break;
    case 'W': robot.saludar(); break;
    case 'X': robot.soltar(); break;
    case 'O': robot.empezar(); break;
    case 'V': robot.velocidad(v[0]); break;
    case 'H': robot.altura(v[0]); break;
    case 'D': robot.descanso(v[0]); break;
    case 'Z': robot.zancadas(25, v[0], v[1]); break;  // el largo lo manda la interfaz en cada M
    // Control total
    case 'J': robot.articulacion(cual / 3, cual % 3, constrain(v[1], -90, 90)); break;
    case 'F':
      robot.pie(pata, v[1], v[2], v[3]);
      robot.mover();
      break;
    case 'C':
      robot.cuerpo(v[0], v[1], v[2]);
      robot.mover();
      break;
  }
  Serial.print('E');
  for (uint8_t i = 0; i < 12; i++) {
    Serial.print(' ');
    Serial.print(robot.ajuste(i));
  }
  uint16_t bits = 0;
  for (uint8_t i = 0; i < 12; i++) bits |= robot.invertido(i) << i;
  Serial.print(' ');
  Serial.print(bits);
  Serial.print(' ');
  Serial.println(robot.fueraDeAlcance());
}

void setup() {
  Serial.begin(115200);
  robot.empezar();
  robot.referencia();
  ayuda();
  elegir(0);
  Serial.println(F("LISTO"));
}

void loop() {
  robot.esperar();
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case '#': return orden();
    case 'd': return elegir((n + 1) % 12);
    case 'a': return elegir((n + 11) % 12);
    case 'w': robot.ajustar(n, constrain(robot.ajuste(n) + 1, -90, 90)); break;
    case 's': robot.ajustar(n, constrain(robot.ajuste(n) - 1, -90, 90)); break;
    case 'W': robot.ajustar(n, constrain(robot.ajuste(n) + 5, -90, 90)); break;
    case 'S': robot.ajustar(n, constrain(robot.ajuste(n) - 5, -90, 90)); break;
    case 'i': robot.invertir(n); break;
    case 't':
      Serial.print(F("Debe "));
      Serial.println(DEBE[n % 3]);
      probar(n);
      Serial.println(F("Si fue al reves, pulsa i"));
      break;
    case 'g':
      robot.guardarCalibracion();
      Serial.println(F("Guardado"));
      return;
    case 'b':
      robot.borrarCalibracion();
      robot.referencia();
      Serial.println(F("Calibracion borrada"));
      break;
    case '?': return ayuda();
    default: return;
  }
  estado();
}
