#pragma once
struct Servo {
  int us = 0;
  bool puesto = false;
  void attach(int) { puesto = true; }
  void detach() { puesto = false; }
  bool attached() { return puesto; }
  void writeMicroseconds(int v) { us = v; }
};
