// Graba lo que hace la libreria en cada movimiento, para el simulador de la web: test/grabar.sh
// Escribe en JSON los 12 angulos (en decimas de grado) cada CUADRO milisegundos.
#include <stdio.h>

#include <Aranya.h>
#include <EEPROM.h>

EepromFalsa EEPROM;
void (*alEsperar)();
unsigned long reloj;

static Aranya robot;
static const unsigned long CUADRO = 40;
static unsigned long ultimo;
static bool primero;

static void cuadro() {
  printf("%s[", primero ? "" : ",");
  primero = false;
  for (int p = 0; p < 4; p++) {
    Angulos a = robot.angulos(p);
    printf("%s%d,%d,%d", p ? "," : "", (int)lroundf(a.cadera * 10), (int)lroundf(a.muslo * 10), (int)lroundf(a.rodilla * 10));
  }
  printf("]");
  ultimo = reloj;
}

static void mirar() {
  if (reloj - ultimo >= CUADRO) cuadro();
}

// El robot quieto: esperar() no llama a delay(), asi que los cuadros se ponen a mano
static void quieto(unsigned long ms) {
  for (unsigned long t = 0; t < ms; t += CUADRO) cuadro();
}

struct Movimiento {
  const char* nombre;
  const char* codigo;  // lo que se enseña en la web: tiene que ser lo mismo que hace `accion`
  void (*accion)();
};

static const Movimiento MOVIMIENTOS[] = {
    {"Avanzar", "robot.avanzar(2);", [] { robot.avanzar(2); }},
    {"Retroceder", "robot.retroceder(2);", [] { robot.retroceder(2); }},
    {"De lado", "robot.lateralDerecha(2);", [] { robot.lateralDerecha(2); }},
    {"Girar", "robot.girarIzquierda(90);", [] { robot.girarIzquierda(90); }},
    {"Andar en curva", "robot.caminar(25, 0, 10, 4);", [] { robot.caminar(25, 0, 10, 4); }},
    {"Saludar", "robot.saludar(2);", [] { robot.saludar(2); }},
    {"Sentarse y levantarse", "robot.sentarse();\nrobot.esperar(800);\nrobot.levantarse();",
     [] {
       robot.sentarse();
       quieto(800);
       robot.levantarse();
     }},
    {"Agacharse y estirarse", "robot.altura(30);\nrobot.esperar(600);\nrobot.altura(70);\nrobot.esperar(600);\nrobot.altura(50);",
     [] {
       robot.altura(30);
       quieto(600);
       robot.altura(70);
       quieto(600);
       robot.altura(50);
     }},
    {"Bailar",
     "for (int i = 0; i < 3; i++) {\n  robot.cuerpo(20, 0, 0);\n  robot.mover();\n  robot.cuerpo(-20, 0, 0);\n  robot.mover();\n}\nrobot.levantarse();",
     [] {
       for (int i = 0; i < 3; i++) {
         robot.cuerpo(20, 0, 0);
         robot.mover();
         robot.cuerpo(-20, 0, 0);
         robot.mover();
       }
       robot.levantarse();
     }},
    {"Levantar una pata",
     "robot.cuerpo(15, -15, 0);\nrobot.mover();\nrobot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);\nrobot.mover();\nrobot.esperar(800);\n"
     "robot.pie(DELANTERA_IZQUIERDA, -15, 15, 0);\nrobot.mover();\nrobot.levantarse();",
     [] {
       robot.cuerpo(15, -15, 0);
       robot.mover();
       robot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);
       robot.mover();
       quieto(800);
       robot.pie(DELANTERA_IZQUIERDA, -15, 15, 0);
       robot.mover();
       robot.levantarse();
     }},
};

static void texto(const char* s) {
  putchar('"');
  for (; *s; s++) *s == '\n' ? printf("\\n") : putchar(*s);
  putchar('"');
}

int main() {
  robot.descanso(0);
  robot.empezar();
  alEsperar = mirar;
  printf("{\"cuadro\":%lu,\"medidas\":{\"cadera\":%g,\"muslo\":%g,\"pierna\":%g,\"ejeX\":%g,\"ejeY\":%g},\"movimientos\":[\n", CUADRO,
         ARANYA_CADERA, ARANYA_MUSLO, ARANYA_PIERNA, ARANYA_EJE_X, ARANYA_EJE_Y);
  bool otro = false;
  for (const Movimiento& m : MOVIMIENTOS) {
    printf("%s{\"nombre\":", otro ? ",\n" : "");
    otro = true;
    texto(m.nombre);
    printf(",\"codigo\":");
    texto(m.codigo);
    printf(",\"cuadros\":[");
    primero = true;
    quieto(400);
    m.accion();
    quieto(600);
    printf("]}");
  }
  printf("\n]}\n");
}
