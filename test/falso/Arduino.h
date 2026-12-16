// Arduino de mentira para probar la libreria en el ordenador
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

#include <algorithm>
using std::max;
using std::min;
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

extern void (*alEsperar)();  // la prueba mira el robot en cada delay()
extern unsigned long reloj;
inline unsigned long millis() { return reloj++; }
inline void delay(unsigned long ms) {
  reloj += ms;
  if (alEsperar) alEsperar();
}
