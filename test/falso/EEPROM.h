#pragma once
#include <stdint.h>
struct EepromFalsa {
  uint8_t dato[32];
  EepromFalsa() {
    for (uint8_t& d : dato) d = 0xFF;
  }
  uint8_t read(int i) { return dato[i]; }
  void update(int i, uint8_t v) { dato[i] = v; }
};
extern EepromFalsa EEPROM;
