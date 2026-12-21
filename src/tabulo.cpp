// Aranya como robot de Tabulo / Papelbot: obedece por USB las fichas que lee la estacion
// (https://papelbot.ignacio.tech, boton USB). Subelo con: pio run -e tabulo -t upload
//
// Protocolo de lineas a 115200 (docs/protocolo.md de Tabulo): HELLO, MOVE F|B cm, TURN L|R grados,
// SPEED, STOP y HB. Cada orden contesta OK al terminar, o ERR y un codigo.
#include <Aranya.h>

Aranya robot;

const float CM_POR_PASO = 2.5;  // zancadas() al empezar: 25 mm
const uint8_t TRAMO_PASOS = 4;  // entre tramo y tramo se mira si han mandado parar
const float TRAMO_GRADOS = 45;
const unsigned long SIN_LATIDO_MS = 1000;  // la estacion late cada 300 ms: sin latido, se para

char linea[24];
uint8_t largo = 0;
unsigned long latido = 0;

// true cuando ha llegado una linea entera; queda en `linea`
bool leer() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      linea[largo] = 0;
      largo = 0;
      return true;
    }
    if (c != '\r' && largo < sizeof linea - 1) linea[largo++] = c;
  }
  return false;
}

// Entre tramos: true si hay que dejarlo, por un STOP o porque la estacion ya no late.
// Los movimientos no se pueden cortar a medias: lo que llega mientras tanto espera en el puerto.
bool cortar() {
  while (leer()) {
    latido = millis();
    if (strstr(linea, "STOP")) {  // strstr: si el puerto se lleno, la linea puede venir con restos
      Serial.println(F("ERR E07"));  // la orden cortada
      Serial.println(F("OK"));       // el STOP
      return true;
    }
  }
  if (millis() - latido < SIN_LATIDO_MS) return false;
  Serial.println(F("ERR E07"));
  return true;
}

void andar(bool adelante, int cm) {
  int pasos = max(1, (int)lroundf(cm / CM_POR_PASO));
  while (pasos > 0) {
    uint8_t tramo = min(pasos, (int)TRAMO_PASOS);
    adelante ? robot.avanzar(tramo) : robot.retroceder(tramo);
    pasos -= tramo;
    if (cortar()) return;
  }
  Serial.println(F("OK"));
}

void girar(bool izquierda, int grados) {
  float quedan = grados;
  while (quedan > 0) {
    float tramo = min(quedan, TRAMO_GRADOS);
    robot.girarIzquierda(izquierda ? tramo : -tramo);
    quedan -= tramo;
    if (cortar()) return;
  }
  Serial.println(F("OK"));
}

void setup() {
  Serial.begin(115200);
  robot.empezar();
  robot.velocidad(260);  // al paso de fabrica (120) una ficha "Avanza" tarda casi un minuto
}

void loop() {
  robot.esperar(0);  // si lleva un rato quieta se sienta y descansa los servos
  if (!leer() || !strcmp(linea, "HB")) return;
  latido = millis();
  char sentido;
  int n;
  if (!strcmp(linea, "HELLO")) {
    Serial.println(F("HELLO 1 - Aranya"));  // protocolo 1, sin pinza ni sensor de distancia
    Serial.println(F("OK"));
  } else if (!strncmp(linea, "SPEED ", 6) || !strcmp(linea, "STOP")) {
    Serial.println(F("OK"));  // anda siempre a su paso
  } else if (sscanf(linea, "MOVE %c %d", &sentido, &n) == 2 && (sentido == 'F' || sentido == 'B')) {
    if (n < 1 || n > 200) return (void)Serial.println(F("ERR E02"));
    robot.levantarse();  // por si estaba descansando
    andar(sentido == 'F', n);
  } else if (sscanf(linea, "TURN %c %d", &sentido, &n) == 2 && (sentido == 'L' || sentido == 'R')) {
    if (n < 1 || n > 360) return (void)Serial.println(F("ERR E02"));
    robot.levantarse();
    girar(sentido == 'L', n);
  } else {
    Serial.println(F("ERR E01"));
  }
}
