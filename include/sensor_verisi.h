#pragma once
#include <Arduino.h>

// Tum sensorlerin tek bir andaki olcumu.
// Simulasyon da gercek sensorler de bu yapiyi doldurur;
// alarm mantigi verinin nereden geldigini bilmez.
struct SensorVerisi {
  float coPpm     = 0;     // karbonmonoksit (MQ-7), ppm
  float yaniciLel = 0;     // yanici gaz (MQ-2), % patlama alt siniri
  float bacaC     = 25;    // baca sicakligi (NTC), derece C
  bool  suVar     = false; // su sizintisi sensoru
  bool  kapiAcik  = false; // manyetik kapi sensoru
};