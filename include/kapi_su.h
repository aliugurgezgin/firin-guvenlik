#pragma once
#include <Arduino.h>

// Kapi (manyetik reed) ve su sizintisi sensorleri
namespace KapiSu {
  void baslat();
  void guncelle();      // loop'ta her turda cagrilir, bloklamaz
  bool kapiAcik();      // debounce edilmis kapi durumu
  bool suVar();         // histerezisli su durumu
  uint16_t suMv();      // son su olcumu (mV), esik ayari icin
}