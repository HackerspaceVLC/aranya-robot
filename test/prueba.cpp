// Prueba en el ordenador: test/probar.sh
// Comprueba la cinematica y que, en todos los movimientos sencillos, los pies llegan,
// ningun servo se sale de su recorrido y el peso queda sobre las patas apoyadas.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <Aranya.h>
#include <EEPROM.h>

EepromFalsa EEPROM;
void (*alEsperar)();
unsigned long reloj;

static Aranya robot;
static float margenMinimo, usMin, usMax;

// mm del centro del cuerpo al borde del poligono de las patas apoyadas (negativo: se cae)
static float margen() {
  float suelo = 0;
  for (int p = 0; p < 4; p++) suelo = min(suelo, robot.posicion(p).z);
  Punto a[4];
  int n = 0;
  for (int p = 0; p < 4; p++)
    if (robot.posicion(p).z < suelo + 1) a[n++] = robot.posicion(p);
  assert(n >= 3);
  float m = 1e9;
  for (int i = 0; i < n; i++) {  // las patas van en horario: dentro queda a la derecha
    Punto p = a[i], q = a[(i + 1) % n];
    float ex = q.x - p.x, ey = q.y - p.y;
    m = min(m, (ex * p.y - ey * p.x) / hypotf(ex, ey));
  }
  return m;
}

static void mirar() {
  margenMinimo = min(margenMinimo, margen());
  for (int n = 0; n < 12; n++) {
    if (!robot.servo(n).puesto) continue;
    usMin = min(usMin, (float)robot.servo(n).us);
    usMax = max(usMax, (float)robot.servo(n).us);
  }
}

static void comprobar(const char* nombre, void (*accion)()) {
  margenMinimo = 1e9, usMin = 1e9, usMax = 0;
  accion();
  float gMin = (usMin - 544) * 180 / 1856, gMax = (usMax - 544) * 180 / 1856;
  printf("%-18s margen %5.1f mm   servos %3.0f a %3.0f grados\n", nombre, margenMinimo, gMin, gMax);
  assert(!robot.fueraDeAlcance());
  assert(margenMinimo > 10);
  assert(gMin > 5 && gMax < 175);
  for (int p = 0; p < 4; p++) {  // acaba donde empezo
    Punto a = robot.posicion(p), r = robot.reposo(p);
    assert(fabsf(a.x - r.x) + fabsf(a.y - r.y) + fabsf(a.z - r.z) < 0.01f);
  }
}

int main() {
  // Pose de referencia: muslo horizontal y pierna vertical
  for (int p = 0; p < 4; p++) {
    Punto pie = directa(p, {0, 0, 0});
    float diagonal = ARANYA_CADERA + ARANYA_MUSLO;
    assert(fabsf(pie.x - LADO_X[p] * (ARANYA_EJE_X + diagonal * 0.70711f)) < 0.01f);
    assert(fabsf(pie.y - LADO_Y[p] * (ARANYA_EJE_Y + diagonal * 0.70711f)) < 0.01f);
    assert(fabsf(pie.z + ARANYA_PIERNA) < 0.01f);
  }
  // La inversa deshace la directa
  for (int p = 0; p < 4; p++)
    for (float c = -60; c <= 60; c += 20)
      for (float m = -40; m <= 60; m += 20)
        for (float r = -50; r <= 60; r += 22) {
          // Con el pie por dentro del eje del muslo hay otra postura que llega al mismo sitio
          if (ARANYA_MUSLO * cosf(m / 57.3f) + ARANYA_PIERNA * sinf((m + r) / 57.3f) < 5) continue;
          Angulos a;
          assert(inversa(p, directa(p, {c, m, r}), a));
          assert(fabsf(a.cadera - c) + fabsf(a.muslo - m) + fabsf(a.rodilla - r) < 0.05f);
        }
  // Lo que no alcanza lo dice
  Angulos a;
  assert(!inversa(0, {300, 300, 0}, a));

  alEsperar = mirar;
  if (getenv("AJUSTES")) {  // ajustes de un robot real: AJUSTES="-6 -12 ..." sh test/probar.sh
    char* resto = getenv("AJUSTES");
    robot.empezar();
    for (int n = 0; n < 12; n++) robot.ajustar(n, strtol(resto, &resto, 10));
    robot.guardarCalibracion();
  }
  comprobar("empezar", [] { robot.empezar(); });
  comprobar("avanzar", [] { robot.avanzar(2); });
  comprobar("retroceder", [] { robot.retroceder(2); });
  comprobar("lateralDerecha", [] { robot.lateralDerecha(2); });
  comprobar("lateralIzquierda", [] { robot.lateralIzquierda(2); });
  comprobar("girarIzquierda", [] { robot.girarIzquierda(90); });
  comprobar("girarDerecha", [] { robot.girarDerecha(45); });
  comprobar("saludar", [] { robot.saludar(); });
  comprobar("sentarse", [] { robot.sentarse(), robot.levantarse(); });
  comprobar("altura", [] { robot.altura(65), robot.altura(50); });

  // Tras un rato quieta se sienta y apaga los servos; al moverse los enciende
  robot.descanso(30);
  robot.esperar(29000);
  assert(robot.servo(0).puesto);
  robot.esperar(2000);
  assert(!robot.servo(0).puesto && !robot.servo(11).puesto);
  comprobar("tras descansar", [] { robot.levantarse(); });
  assert(robot.servo(0).puesto && robot.servo(11).puesto);

  // La calibracion se guarda y vuelve
  alEsperar = nullptr;
  robot.ajustar(4, -7);
  robot.invertir(4);
  robot.guardarCalibracion();
  Aranya otra;
  otra.empezar();
  assert(otra.ajuste(4) == -7 && otra.invertido(4) && !otra.invertido(5));
  puts("Todo bien");
}
