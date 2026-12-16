// Aranya: robot cuadrupedo de 12 servos (3 por pata) con Arduino Nano.
//
// Cableado por defecto, pines 2 a 13, en el sentido de las agujas del reloj visto desde arriba
// y de dentro hacia fuera en cada pata:
//   delantera derecha   2 cadera   3 muslo   4 rodilla
//   trasera derecha     5 cadera   6 muslo   7 rodilla
//   trasera izquierda   8 cadera   9 muslo  10 rodilla
//   delantera izquierda 11 cadera 12 muslo  13 rodilla
//
// Tres niveles, de mas facil a control total:
//   1. avanzar(), girarIzquierda(), saludar()...
//   2. pie() y cuerpo() en milimetros + mover(): la cinematica inversa calcula los angulos
//   3. articulacion() en grados, servo() en microsegundos
#pragma once
#include <Arduino.h>
#include <Servo.h>

#include "Cinematica.h"

class Aranya {
 public:
  // Lee la calibracion, enciende los servos de uno en uno y se pone de pie
  void empezar();

  // ---- 1. Sencillo ----
  void avanzar(uint8_t pasos = 1);
  void retroceder(uint8_t pasos = 1);
  void lateralDerecha(uint8_t pasos = 1);
  void lateralIzquierda(uint8_t pasos = 1);
  void girarIzquierda(float grados = 90);
  void girarDerecha(float grados = 90);
  void levantarse();
  void sentarse();
  void saludar(uint8_t veces = 3);
  void velocidad(float mmPorSegundo);  // de los pies; 120 al empezar
  void altura(float mm);               // del cuerpo sobre el suelo; 50 al empezar
  // Forma de andar: mm que avanza cada paso, mm que sube el pie y mm que se aparta el cuerpo
  // de la pata que levanta. Al empezar: 25, 20 y 15
  void zancadas(float largo, float levanta, float aparta);
  void soltar();                       // apaga los servos. Se encienden solos al volver a moverse
  // Como delay(), pero si lleva mas de descanso() segundos quieta se sienta y apaga los servos
  void esperar(unsigned long ms = 0);
  void descanso(uint16_t segundos);    // 30 al empezar; 0 = no apagarlos nunca

  // ---- 2. En milimetros ----
  // Cada paso mueve el cuerpo `adelante` y `derecha` mm y lo gira `giro` grados (+ = izquierda)
  void caminar(float adelante, float derecha, float giro, uint8_t pasos = 1);
  // Mueve el cuerpo sin mover los pies del suelo (derecha, adelante, arriba). Hace falta mover()
  void cuerpo(float x, float y, float z);
  // Destino de un pie respecto a su sitio de reposo (derecha, adelante, arriba). Hace falta mover()
  void pie(uint8_t pata, float x, float y, float z);
  // Lleva todos los pies a su destino a la vez y en linea recta. Devuelve false si alguno no llega
  bool mover();
  Punto reposo(uint8_t pata) const;                           // sitio de reposo, en ejes del cuerpo
  Punto posicion(uint8_t pata) const { return _pie[pata]; }   // donde esta el pie ahora
  Angulos angulos(uint8_t pata) const { return _ang[pata]; }  // angulos de la pata ahora
  // true si algun movimiento pidio algo imposible desde la ultima vez que se pregunto
  bool fueraDeAlcance();

  // ---- 3. Control total ----
  // Angulo de una articulacion en grados (ver Cinematica.h), al momento y sin interpolar
  void articulacion(uint8_t pata, uint8_t cual, float grados);
  void referencia();                         // a la pose de calibrar: tumbada, pies en los circulos
  static float anguloCalibrar(uint8_t cual);  // angulo de CADERA, MUSLO o RODILLA en esa pose
  Servo& servo(uint8_t n) { return _servo[n]; }  // n = pata * 3 + articulacion. Sin calibracion
  void pines(const uint8_t doce[12]);        // antes de empezar(), si el cableado es otro

  // ---- Calibracion (la usa src/calibrar.cpp) ----
  int8_t ajuste(uint8_t n) const { return _ajuste[n]; }
  void ajustar(uint8_t n, int8_t grados);
  bool invertido(uint8_t n) const { return _invertido >> n & 1; }
  void invertir(uint8_t n);
  void guardarCalibracion();
  void borrarCalibracion();

 private:
  Servo _servo[12];
  uint8_t _pin[12] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
  int8_t _ajuste[12] = {};
  uint16_t _invertido = 0;
  Punto _pie[4], _meta[4];
  Angulos _ang[4];
  float _velocidad = 120, _altura = 50, _paso = 25, _levanta = 20, _inclina = 15;
  unsigned long _ultimo = 0;
  uint16_t _descanso = 30;
  bool _suelta = true;
  bool _fuera = false;

  void escribir(uint8_t n, float grados);
  void colocar(uint8_t pata);
  Punto apoyo(uint8_t pata, float u, float dx, float dy, float giro) const;
  void zancada(uint8_t pata, float u[4], float destino, float dx, float dy, float giro);
};
