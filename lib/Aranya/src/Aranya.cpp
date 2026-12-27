#include "Aranya.h"

#include <EEPROM.h>
#include <math.h>

static const float ALCANCE = 85;       // mm del eje de la cadera al pie en reposo, en diagonal
static const float ALTURA_SENTADA = ARANYA_ALTURA_EJE;  // el cuerpo toca el suelo
static const float PASO_GIRO = 20;     // grados que gira cada paso de girar
static const uint8_t TIC = 20;         // ms entre posiciones intermedias: los servos leen cada 20
static const uint8_t MAGIA = 0xA7;     // marca de que la EEPROM tiene una calibracion

// Hacia donde gira cada servo al aumentar su angulo. Es una suposicion del montaje:
// el calibrador (tecla t) lo comprueba y la tecla i lo invierte servo a servo.
static const int8_t SENTIDO[12] = {1, -1, 1, 1, 1, -1, 1, -1, 1, 1, 1, -1};

// Orden de las zancadas al ir hacia delante. En las otras direcciones se gira con el rumbo
// (ver caminar): asi el peso queda igual de lejos del borde del triangulo en las cuatro
static const uint8_t ORDEN[4] = {DELANTERA_IZQUIERDA, TRASERA_DERECHA, DELANTERA_DERECHA,
                                 TRASERA_IZQUIERDA};

// ---- Servos ----

void Aranya::escribir(uint8_t n, float grados) {
  _ultimo = millis();
  if (_suelta) {  // estaba descansando: se encienden todos a la vez, cada uno donde se quedo
    _suelta = false;
    for (uint8_t i = 0; i < 12; i++) _servo[i].attach(_pin[i]);
  }
  // El ajuste de cada servo se midio en la pose de calibrar: los angulos se cuentan desde ella
  float v = 90 + (invertido(n) ? -SENTIDO[n] : SENTIDO[n]) * (grados - anguloCalibrar(n % 3)) + _ajuste[n];
  if (v < 0 || v > 180) _fuera = true;
  v = v < 0 ? 0 : v > 180 ? 180 : v;
  // Microsegundos y no write(): da pasos de menos de un grado y el movimiento sale mas fino
  _servo[n].writeMicroseconds(544 + v * (2400 - 544) / 180);
}

void Aranya::colocar(uint8_t pata) {
  if (!inversa(pata, _pie[pata], _ang[pata])) _fuera = true;
  escribir(pata * 3 + CADERA, _ang[pata].cadera);
  escribir(pata * 3 + MUSLO, _ang[pata].muslo);
  escribir(pata * 3 + RODILLA, _ang[pata].rodilla);
}

void Aranya::articulacion(uint8_t pata, uint8_t cual, float grados) {
  (cual == CADERA ? _ang[pata].cadera : cual == MUSLO ? _ang[pata].muslo : _ang[pata].rodilla) = grados;
  escribir(pata * 3 + cual, grados);
  _meta[pata] = _pie[pata] = directa(pata, _ang[pata]);
}

float Aranya::anguloCalibrar(uint8_t cual) {
  static const Angulos a = calibrar();
  return cual == CADERA ? a.cadera : cual == MUSLO ? a.muslo : a.rodilla;
}

void Aranya::referencia() {
  for (uint8_t n = 0; n < 12; n++) articulacion(n / 3, n % 3, anguloCalibrar(n % 3));
}

void Aranya::pines(const uint8_t doce[12]) { memcpy(_pin, doce, 12); }

void Aranya::soltar() {
  for (Servo& s : _servo) s.detach();
  _suelta = true;
}

void Aranya::descanso(uint16_t segundos) { _descanso = segundos; }

void Aranya::esperar(unsigned long ms) {
  unsigned long inicio = millis();
  for (;;) {
    // Sujetar el peso calienta los servos: tras un rato quieta se sienta y los apaga
    if (!_suelta && _descanso && millis() - _ultimo > _descanso * 1000UL) {
      sentarse();
      soltar();
    }
    if (millis() - inicio >= ms) return;
    delay(1);
  }
}

void Aranya::empezar() {
  if (EEPROM.read(0) == MAGIA) {
    for (uint8_t n = 0; n < 12; n++) _ajuste[n] = EEPROM.read(1 + n);
    _invertido = EEPROM.read(13) | EEPROM.read(14) << 8;
  }
  // Arranca sentada: no se sabe donde estaban los servos, y asi el salto es pequeno.
  // De uno en uno para que el tiron de corriente no reinicie el Arduino.
  for (uint8_t p = 0; p < 4; p++) {
    _ang[p] = calibrar();
    _meta[p] = _pie[p] = directa(p, _ang[p]);
  }
  _suelta = false;
  for (uint8_t p = 0; p < 4; p++) {
    colocar(p);
    for (uint8_t n = p * 3; n < p * 3 + 3; n++) _servo[n].attach(_pin[n]);
    delay(150);
  }
  levantarse();
}

// ---- Calibracion ----

void Aranya::ajustar(uint8_t n, int8_t grados) {
  _ajuste[n] = grados;
  articulacion(n / 3, n % 3, anguloCalibrar(n % 3));
}

void Aranya::invertir(uint8_t n) { _invertido ^= 1 << n; }

void Aranya::guardarCalibracion() {
  EEPROM.update(0, MAGIA);
  for (uint8_t n = 0; n < 12; n++) EEPROM.update(1 + n, _ajuste[n]);
  EEPROM.update(13, _invertido & 0xFF);
  EEPROM.update(14, _invertido >> 8);
}

void Aranya::borrarCalibracion() {
  EEPROM.update(0, 0xFF);
  memset(_ajuste, 0, 12);
  _invertido = 0;
}

// ---- Milimetros ----

Punto Aranya::reposo(uint8_t pata) const {
  const float d = ALCANCE * 0.70711f;
  return {LADO_X[pata] * (ARANYA_EJE_X + d), LADO_Y[pata] * (ARANYA_EJE_Y + d), -_altura};
}

void Aranya::pie(uint8_t pata, float x, float y, float z) {
  Punto r = reposo(pata);
  _meta[pata] = {r.x + x, r.y + y, r.z + z};
}

void Aranya::cuerpo(float x, float y, float z) {
  for (uint8_t p = 0; p < 4; p++) pie(p, -x, -y, -z);
}

bool Aranya::mover() {
  Punto desde[4];
  float lejos = 0;
  for (uint8_t p = 0; p < 4; p++) {
    desde[p] = _pie[p];
    float dx = _meta[p].x - desde[p].x, dy = _meta[p].y - desde[p].y, dz = _meta[p].z - desde[p].z;
    lejos = max(lejos, sqrtf(dx * dx + dy * dy + dz * dz));
  }
  bool antes = _fuera;
  _fuera = false;
  uint16_t tics = max(1.0f, lejos / _velocidad * 1000 / TIC);
  for (uint16_t k = 1; k <= tics; k++) {
    float t = (float)k / tics;
    for (uint8_t p = 0; p < 4; p++) {
      _pie[p] = {desde[p].x + (_meta[p].x - desde[p].x) * t, desde[p].y + (_meta[p].y - desde[p].y) * t,
                 desde[p].z + (_meta[p].z - desde[p].z) * t};
      colocar(p);
    }
    delay(TIC);
  }
  bool bien = !_fuera;
  _fuera |= antes;
  return bien;
}

bool Aranya::fueraDeAlcance() {
  bool f = _fuera;
  _fuera = false;
  return f;
}

void Aranya::zancadas(float largo, float levanta, float aparta) {
  _paso = constrain(largo, 5, 80);
  _levanta = constrain(levanta, 5, 70);
  _inclina = constrain(aparta, 0, 40);
}

void Aranya::velocidad(float mmPorSegundo) { _velocidad = constrain(mmPorSegundo, 10, 400); }

void Aranya::levantarse() {
  for (uint8_t p = 0; p < 4; p++) _meta[p] = reposo(p);
  mover();
}

// Sentada es la pose de calibrar: el cuerpo en el suelo y los servos lejos de sus topes
void Aranya::sentarse() {
  for (uint8_t p = 0; p < 4; p++) _meta[p] = directa(p, calibrar());
  mover();
}

void Aranya::altura(float mm) {
  _altura = constrain(mm, ALTURA_SENTADA, 90);
  levantarse();
}

// ---- Caminar ----

// Sitio de apoyo de un pie: su reposo adelantado `u` pasos en el sentido de la marcha.
// Al bajar u, el pie va hacia atras por el suelo y eso empuja el cuerpo hacia delante.
Punto Aranya::apoyo(uint8_t pata, float u, float dx, float dy, float giro) const {
  Punto r = reposo(pata);
  float g = u * giro * 0.0174533f, c = cosf(g), s = sinf(g);
  return {r.x * c - r.y * s + u * dx, r.x * s + r.y * c + u * dy, r.z};
}

// Levanta una pata y la lleva a `destino`. Antes el cuerpo se aparta de ella para que
// el peso quede dentro del triangulo que forman las otras tres.
void Aranya::zancada(uint8_t pata, float u[4], float destino, float dx, float dy, float giro) {
  for (uint8_t fase = 0; fase < 4; fase++) {
    if (fase == 2) u[pata] = destino;
    for (uint8_t p = 0; p < 4; p++) {
      _meta[p] = apoyo(p, u[p], dx, dy, giro);
      _meta[p].x += LADO_X[pata] * _inclina;
      _meta[p].y += LADO_Y[pata] * _inclina;
    }
    if (fase == 1 || fase == 2) _meta[pata].z += _levanta;
    mover();
  }
}

void Aranya::caminar(float adelante, float derecha, float giro, uint8_t pasos) {
  // Cada pie pisa de +3/8 a -3/8 de paso: tras cada zancada el cuerpo avanza 1/4 de paso
  float u[4] = {0, 0, 0, 0};
  // Cuartos de vuelta del rumbo en horario, como se numeran las patas: delante, derecha, atras, izquierda
  uint8_t rumbo = fabsf(adelante) >= fabsf(derecha) ? (adelante < 0 ? 2 : 0) : (derecha > 0 ? 1 : 3);
  while (pasos--) {
    for (uint8_t orden : ORDEN) {
      zancada((orden + rumbo) % 4, u, 0.375f, derecha, adelante, giro);
      for (float& v : u) v -= 0.25f;
    }
  }
  for (uint8_t orden : ORDEN) zancada((orden + rumbo) % 4, u, 0, derecha, adelante, giro);
  levantarse();
}

void Aranya::avanzar(uint8_t pasos) { caminar(_paso, 0, 0, pasos); }
void Aranya::retroceder(uint8_t pasos) { caminar(-_paso, 0, 0, pasos); }
void Aranya::lateralDerecha(uint8_t pasos) { caminar(0, _paso, 0, pasos); }
void Aranya::lateralIzquierda(uint8_t pasos) { caminar(0, -_paso, 0, pasos); }

void Aranya::girarIzquierda(float grados) {
  uint8_t pasos = max(1.0f, ceilf(fabsf(grados) / PASO_GIRO));
  caminar(0, 0, grados / pasos, pasos);
}

void Aranya::girarDerecha(float grados) { girarIzquierda(-grados); }

void Aranya::saludar(uint8_t veces) {
  cuerpo(-_inclina, -_inclina, 0);  // el peso atras a la izquierda para soltar la delantera derecha
  mover();
  while (veces--) {
    pie(DELANTERA_DERECHA, 45, 15, 60);
    mover();
    pie(DELANTERA_DERECHA, 15, 45, 60);
    mover();
  }
  pie(DELANTERA_DERECHA, _inclina, _inclina, 0);  // primero el pie al suelo, luego el cuerpo al centro
  mover();
  levantarse();
}
