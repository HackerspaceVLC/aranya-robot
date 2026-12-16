/**
 * @file Aranya.h
 * @brief Robot cuadrupedo de 12 servos (3 por pata) con Arduino Nano.
 *
 * Cableado por defecto, pines 2 a 13, en el sentido de las agujas del reloj visto desde arriba
 * y de dentro hacia fuera en cada pata:
 *
 *     delantera derecha   2 cadera   3 muslo   4 rodilla
 *     trasera derecha     5 cadera   6 muslo   7 rodilla
 *     trasera izquierda   8 cadera   9 muslo  10 rodilla
 *     delantera izquierda 11 cadera 12 muslo  13 rodilla
 *
 * Tres niveles, de mas facil a control total:
 *   1. avanzar(), girarIzquierda(), saludar()...
 *   2. pie() y cuerpo() en milimetros + mover(): la cinematica inversa calcula los angulos
 *   3. articulacion() en grados, servo() en microsegundos
 *
 * Manual: docs/referencia.md (todas las ordenes) y docs/recetas.md (como hacer cosas).
 */
#pragma once
#include <Arduino.h>
#include <Servo.h>

#include "Cinematica.h"

/**
 * @brief El robot. Crea uno solo: `Aranya robot;`
 *
 * Todos los movimientos esperan a terminar antes de volver.
 *
 * @code
 * #include <Aranya.h>
 * Aranya robot;
 *
 * void setup() { robot.empezar(); }
 *
 * void loop() {
 *   robot.avanzar(3);
 *   robot.girarIzquierda(90);
 *   robot.esperar(1000);
 * }
 * @endcode
 */
class Aranya {
 public:
  /**
   * @brief Lee la calibracion, enciende los servos de uno en uno y se pone de pie.
   *
   * Va en setup(), antes de cualquier otra orden menos pines().
   */
  void empezar();

  /** @name 1. Sencillo */
  ///@{

  /** @brief Camina hacia delante. @param pasos Cuantos pasos; cada uno avanza el largo de zancadas(). */
  void avanzar(uint8_t pasos = 1);
  /** @brief Camina hacia atras. @param pasos Cuantos pasos. */
  void retroceder(uint8_t pasos = 1);
  /** @brief Camina de lado a la derecha, sin girar. @param pasos Cuantos pasos. */
  void lateralDerecha(uint8_t pasos = 1);
  /** @brief Camina de lado a la izquierda, sin girar. @param pasos Cuantos pasos. */
  void lateralIzquierda(uint8_t pasos = 1);
  /** @brief Gira sobre si mismo a la izquierda. @param grados Cuanto gira en total. */
  void girarIzquierda(float grados = 90);
  /** @brief Gira sobre si mismo a la derecha. @param grados Cuanto gira en total. */
  void girarDerecha(float grados = 90);
  /** @brief Se pone de pie, con los cuatro pies en su sitio de reposo. */
  void levantarse();
  /** @brief Baja hasta apoyar el cuerpo en el suelo (la pose de calibrar). */
  void sentarse();
  /** @brief Levanta la pata delantera derecha y saluda. @param veces Cuantas veces la mueve. */
  void saludar(uint8_t veces = 3);
  /** @brief Velocidad de los pies. @param mmPorSegundo De 10 a 400; 120 al empezar. */
  void velocidad(float mmPorSegundo);
  /** @brief Altura del cuerpo sobre el suelo; el robot se recoloca. @param mm De 20 a 90; 50 al empezar. */
  void altura(float mm);
  /**
   * @brief Forma de andar. Al empezar: 25, 20 y 15.
   * @param largo   mm que avanza cada paso (5 a 80)
   * @param levanta mm que sube el pie al dar el paso (5 a 70)
   * @param aparta  mm que se aparta el cuerpo de la pata que va a levantar (0 a 40)
   */
  void zancadas(float largo, float levanta, float aparta);
  /** @brief Apaga los servos. Se encienden solos al volver a moverse. Mejor despues de sentarse(). */
  void soltar();
  /**
   * @brief Como delay(), pero si lleva mas de descanso() segundos quieta se sienta y apaga los servos.
   * @param ms Milisegundos que espera; con 0 solo hace la comprobacion.
   */
  void esperar(unsigned long ms = 0);
  /** @brief Tiempo quieta antes de apagar los servos. @param segundos 30 al empezar; 0 = nunca. */
  void descanso(uint16_t segundos);

  ///@}
  /** @name 2. En milimetros (x derecha, y adelante, z arriba) */
  ///@{

  /**
   * @brief La marcha completa: `pasos` pasos, cada uno mueve y gira el cuerpo.
   * @param adelante mm hacia delante en cada paso (negativo = atras)
   * @param derecha  mm hacia la derecha en cada paso (negativo = izquierda)
   * @param giro     grados que gira en cada paso (positivo = izquierda)
   * @param pasos    cuantos pasos
   */
  void caminar(float adelante, float derecha, float giro, uint8_t pasos = 1);
  /**
   * @brief Destino del cuerpo sin mover los pies del suelo. Hace falta mover().
   *
   * Cambia el destino de los cuatro pies: para levantar ademas uno, llama a pie() despues.
   */
  void cuerpo(float x, float y, float z);
  /** @brief Destino de un pie respecto a su sitio de reposo. Hace falta mover(). @param pata Una de Pata. */
  void pie(uint8_t pata, float x, float y, float z);
  /**
   * @brief Lleva todos los pies a su destino a la vez y en linea recta.
   * @return false si alguno no llega; entonces va lo mas cerca que puede.
   */
  bool mover();
  /** @brief Sitio de reposo de un pie, en ejes del cuerpo. */
  Punto reposo(uint8_t pata) const;
  /** @brief Donde esta el pie ahora, en ejes del cuerpo. */
  Punto posicion(uint8_t pata) const { return _pie[pata]; }
  /** @brief Angulos de la pata ahora. */
  Angulos angulos(uint8_t pata) const { return _ang[pata]; }
  /** @brief true si algun movimiento pidio algo imposible desde la ultima vez que se pregunto. */
  bool fueraDeAlcance();

  ///@}
  /** @name 3. Control total */
  ///@{

  /**
   * @brief Pone una articulacion en un angulo, al momento y sin interpolar. Aplica la calibracion.
   * @param pata   Una de Pata
   * @param cual   CADERA, MUSLO o RODILLA
   * @param grados Angulo; el significado de cada uno esta en Cinematica.h
   */
  void articulacion(uint8_t pata, uint8_t cual, float grados);
  /** @brief Va a la pose de calibrar: tumbada, pies en los circulos de la plantilla. */
  void referencia();
  /** @brief Angulo de CADERA, MUSLO o RODILLA en la pose de calibrar. */
  static float anguloCalibrar(uint8_t cual);
  /** @brief El Servo de Arduino tal cual, sin calibracion ni limites. @param n pata * 3 + articulacion. */
  Servo& servo(uint8_t n) { return _servo[n]; }
  /** @brief Cambia los pines. Antes de empezar(). @param doce En el orden del cableado por defecto. */
  void pines(const uint8_t doce[12]);

  ///@}
  /** @name Calibracion (la usa src/calibrar.cpp). n = pata * 3 + articulacion */
  ///@{

  /** @brief Correccion de un servo, en grados. */
  int8_t ajuste(uint8_t n) const { return _ajuste[n]; }
  /** @brief Cambia la correccion de un servo y lo lleva a su angulo de calibrar. */
  void ajustar(uint8_t n, int8_t grados);
  /** @brief true si ese servo gira al reves. */
  bool invertido(uint8_t n) const { return _invertido >> n & 1; }
  /** @brief Cambia el sentido de giro de un servo. */
  void invertir(uint8_t n);
  /** @brief Guarda ajustes y sentidos en la EEPROM. */
  void guardarCalibracion();
  /** @brief Deja ajustes y sentidos a cero, tambien en la EEPROM. */
  void borrarCalibracion();

  ///@}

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
