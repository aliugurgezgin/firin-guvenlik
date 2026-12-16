#pragma once
#include <Arduino.h>

// Pil seviyesi olcumu (ileride: sebeke var/yok algilama)
namespace Enerji {
  void baslat();
  void guncelle();          // loop'ta her turda cagrilir, bloklamaz
  bool pilOlculuyor();      // false: pil takili degil ya da olcum kablosu kopuk
  float pilVoltaj();        // filtrelenmis pil voltaji (V)
  uint8_t pilYuzde();       // yaklasik doluluk (%0-100)
  bool pilZayif();          // yuzde PIL_ZAYIF_YUZDE ve alti
}