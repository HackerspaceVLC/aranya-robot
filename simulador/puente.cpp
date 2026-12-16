// La libreria de verdad compilada a WebAssembly para el simulador de la web: simulador/compilar.sh
// Cada orden de Aranya sale como una funcion que llama el navegador (docs/simulador.js). Mientras
// el robot se mueve, cada CUADRO milisegundos se le pasan al navegador los angulos de los servos.
#include <Aranya.h>
#include <EEPROM.h>

#define SALE(nombre) __attribute__((export_name(#nombre))) nombre

EepromFalsa EEPROM;  // vacia: un robot sin desajustes
void (*alEsperar)();
unsigned long reloj;

static Aranya robot;
static const unsigned long CUADRO = 40;
static unsigned long ultimo;
static float datos[14];  // 12 angulos, servos encendidos (1/0) y milisegundos
static float tres[3];    // resultado de posicion(), reposo() y angulos()

extern "C" {
__attribute__((import_module("env"), import_name("cuadro"))) void cuadro();

static void mirar() {
  if (reloj - ultimo < CUADRO) return;
  ultimo = reloj;
  for (int p = 0; p < 4; p++) {
    Angulos a = robot.angulos(p);
    datos[p * 3] = a.cadera, datos[p * 3 + 1] = a.muslo, datos[p * 3 + 2] = a.rodilla;
  }
  datos[12] = robot.servo(0).puesto;
  datos[13] = reloj;
  cuadro();
}

static float* punto(Punto p) {
  tres[0] = p.x, tres[1] = p.y, tres[2] = p.z;
  return tres;
}

float* SALE(datosCuadro)() { return datos; }
void SALE(preparar)() { alEsperar = mirar; }

void SALE(empezar)() { robot.empezar(); }
void SALE(avanzar)(int pasos) { robot.avanzar(pasos); }
void SALE(retroceder)(int pasos) { robot.retroceder(pasos); }
void SALE(lateralDerecha)(int pasos) { robot.lateralDerecha(pasos); }
void SALE(lateralIzquierda)(int pasos) { robot.lateralIzquierda(pasos); }
void SALE(girarIzquierda)(float grados) { robot.girarIzquierda(grados); }
void SALE(girarDerecha)(float grados) { robot.girarDerecha(grados); }
void SALE(levantarse)() { robot.levantarse(); }
void SALE(sentarse)() { robot.sentarse(); }
void SALE(saludar)(int veces) { robot.saludar(veces); }
void SALE(velocidad)(float mmPorSegundo) { robot.velocidad(mmPorSegundo); }
void SALE(altura)(float mm) { robot.altura(mm); }
void SALE(zancadas)(float largo, float levanta, float aparta) { robot.zancadas(largo, levanta, aparta); }
void SALE(soltar)() { robot.soltar(); }
void SALE(esperar)(unsigned long ms) { robot.esperar(ms); }
void SALE(descanso)(int segundos) { robot.descanso(segundos); }
void SALE(caminar)(float adelante, float derecha, float giro, int pasos) { robot.caminar(adelante, derecha, giro, pasos); }
void SALE(cuerpo)(float x, float y, float z) { robot.cuerpo(x, y, z); }
void SALE(pie)(int pata, float x, float y, float z) { robot.pie(pata & 3, x, y, z); }
int SALE(mover)() { return robot.mover(); }
int SALE(fueraDeAlcance)() { return robot.fueraDeAlcance(); }
void SALE(articulacion)(int pata, int cual, float grados) { robot.articulacion(pata & 3, cual % 3, grados); }
void SALE(referencia)() { robot.referencia(); }
// Medidas del robot: cadera, muslo, pierna, eje X, eje Y y altura del eje con el cuerpo en el suelo
float SALE(medida)(int cual) {
  static const float M[] = {ARANYA_CADERA, ARANYA_MUSLO, ARANYA_PIERNA, ARANYA_EJE_X, ARANYA_EJE_Y, ARANYA_ALTURA_EJE};
  return M[cual % 6];
}
float SALE(anguloCalibrar)(int cual) { return Aranya::anguloCalibrar(cual % 3); }
float* SALE(reposo)(int pata) { return punto(robot.reposo(pata & 3)); }
float* SALE(posicion)(int pata) { return punto(robot.posicion(pata & 3)); }
float* SALE(angulos)(int pata) {
  Angulos a = robot.angulos(pata & 3);
  return punto({a.cadera, a.muslo, a.rodilla});
}
// El delay() de Arduino, milisegundo a milisegundo para que el navegador vea pasar el tiempo
void SALE(pausa)(unsigned long ms) {
  while (ms--) delay(1);
}
unsigned long SALE(ahora)() { return millis(); }
}
