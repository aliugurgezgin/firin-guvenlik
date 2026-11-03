#pragma once
#include <Arduino.h>

// Gercek sensorlerin okunmasi. Simdilik sadece NTC (baca sicakligi).
namespace Sensorler {
  void baslat();
  // Basariliysa true doner ve sicakligi 'sicaklikC'ye yazar.
  // NTC takili degilse veya kisa devreyse false doner.
  bool bacaSicakligiOku(float& sicaklikC);
}