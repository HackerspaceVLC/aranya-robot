#include "Cinematica.h"

#include <math.h>

const int8_t LADO_X[4] = {1, 1, -1, -1};
const int8_t LADO_Y[4] = {1, -1, -1, 1};

static const float GRADOS = 57.29578f;
static const float PI_ = 3.14159265f;

static float diagonal(uint8_t pata) { return atan2f(LADO_Y[pata], LADO_X[pata]); }

bool inversa(uint8_t pata, const Punto& pie, Angulos& a) {
  const float M = ARANYA_MUSLO, P = ARANYA_PIERNA;
  float dx = pie.x - LADO_X[pata] * ARANYA_EJE_X;
  float dy = pie.y - LADO_Y[pata] * ARANYA_EJE_Y;

  float giro = atan2f(dy, dx) - diagonal(pata);
  if (giro > PI_) giro -= 2 * PI_;
  if (giro < -PI_) giro += 2 * PI_;

  // Visto de lado, muslo y pierna forman un triangulo con la linea del eje del muslo al pie
  float r = hypotf(dx, dy) - ARANYA_CADERA;
  float d = hypotf(r, pie.z);
  float corto = fabsf(M - P) + 1, largo = M + P - 1;
  bool llega = d >= corto && d <= largo;
  if (d < corto) d = corto;
  if (d > largo) d = largo;

  a.cadera = giro * GRADOS;
  a.muslo = (atan2f(pie.z, r) + acosf((M * M + d * d - P * P) / (2 * M * d))) * GRADOS;
  a.rodilla = acosf((M * M + P * P - d * d) / (2 * M * P)) * GRADOS - 90;
  return llega;
}

Angulos calibrar() {
  float d = (ARANYA_CADERA + ARANYA_MUSLO) * 0.70711f;
  Angulos a;
  inversa(0, {ARANYA_EJE_X + d, ARANYA_EJE_Y + d, -ARANYA_ALTURA_EJE}, a);
  return a;
}

Punto directa(uint8_t pata, const Angulos& a) {
  float giro = diagonal(pata) + a.cadera / GRADOS;
  float m = a.muslo / GRADOS, mr = (a.muslo + a.rodilla) / GRADOS;
  float r = ARANYA_CADERA + ARANYA_MUSLO * cosf(m) + ARANYA_PIERNA * sinf(mr);
  return {LADO_X[pata] * ARANYA_EJE_X + r * cosf(giro), LADO_Y[pata] * ARANYA_EJE_Y + r * sinf(giro),
          ARANYA_MUSLO * sinf(m) - ARANYA_PIERNA * cosf(mr)};
}
