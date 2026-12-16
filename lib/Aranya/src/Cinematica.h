/**
 * @file Cinematica.h
 * @brief Geometria de las patas. No depende de Arduino: se prueba en el ordenador (test/probar.sh).
 *
 * Ejes del cuerpo, en mm, con origen en el centro: x a la derecha, y hacia delante, z hacia arriba.
 *
 * Angulos de cada pata, en grados:
 *
 *     cadera   0 = pata en diagonal hacia fuera      + = gira en antihorario vista desde arriba
 *     muslo    0 = horizontal                        + = sube
 *     rodilla  0 = pierna en escuadra con el muslo   + = se abre (el pie se aleja del cuerpo)
 *
 * POSE DE CALIBRAR: el robot tumbado, con el cuerpo apoyado en el suelo, cada pata en diagonal
 * y cada pie a ARANYA_CADERA + ARANYA_MUSLO del eje de su cadera (los circulos de docs/calibracion-a4.pdf).
 */
#pragma once
#include <stdint.h>

/**
 * @name Medidas de eje a eje, en mm
 * Si tu robot es distinto, cambialas con `build_flags = -DARANYA_MUSLO=60`
 */
///@{
#ifndef ARANYA_CADERA
#define ARANYA_CADERA 27.5f  ///< del eje de la cadera al eje del muslo
#endif
#ifndef ARANYA_MUSLO
#define ARANYA_MUSLO 55.0f  ///< del eje del muslo al eje de la rodilla
#endif
#ifndef ARANYA_PIERNA
#define ARANYA_PIERNA 77.5f  ///< del eje de la rodilla a la punta del pie
#endif
#ifndef ARANYA_ALTURA_EJE
#define ARANYA_ALTURA_EJE 20.0f  ///< del suelo al eje del muslo con el cuerpo apoyado en el suelo
#endif
#ifndef ARANYA_EJE_X
#define ARANYA_EJE_X 35.5f  ///< del centro del cuerpo al eje de la cadera, hacia el lado
#endif
#ifndef ARANYA_EJE_Y
#define ARANYA_EJE_Y 35.0f  ///< del centro del cuerpo al eje de la cadera, hacia delante
#endif
///@}

/** @brief Las cuatro patas, en el sentido de las agujas del reloj vistas desde arriba. */
enum Pata : uint8_t { DELANTERA_DERECHA, TRASERA_DERECHA, TRASERA_IZQUIERDA, DELANTERA_IZQUIERDA };
/** @brief Las tres articulaciones de una pata, de dentro hacia fuera. */
enum Articulacion : uint8_t { CADERA, MUSLO, RODILLA };

/** @brief Un punto en mm, en ejes del cuerpo: x derecha, y adelante, z arriba. */
struct Punto {
  float x, y, z;
};

/** @brief Los tres angulos de una pata, en grados. */
struct Angulos {
  float cadera, muslo, rodilla;
};

/** @brief Lado del cuerpo de cada pata: +1 derecha, -1 izquierda. */
extern const int8_t LADO_X[4];
/** @brief Lado del cuerpo de cada pata: +1 delante, -1 detras. */
extern const int8_t LADO_Y[4];

/**
 * @brief Cinematica inversa: angulos para poner el pie en un punto.
 * @param pata    Una de Pata
 * @param pie     Donde tiene que quedar el pie, en ejes del cuerpo
 * @param angulos Resultado
 * @return false si no llega; entonces da los angulos del punto mas cercano en esa direccion.
 */
bool inversa(uint8_t pata, const Punto& pie, Angulos& angulos);

/** @brief Angulos de la pose de calibrar (iguales en las cuatro patas). */
Angulos calibrar();

/** @brief Cinematica directa: donde queda el pie con esos angulos. */
Punto directa(uint8_t pata, const Angulos& angulos);
