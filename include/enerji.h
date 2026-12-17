#pragma once
#include <Arduino.h>

// Pil seviyesi ve sebeke (elektrik var mi) takibi
namespace Enerji {
  enum class Olay : uint8_t { YOK, ELEKTRIK_KESILDI, ELEKTRIK_GELDI, PIL_ZAYIF };

  void baslat();
  void guncelle();          // loop'ta her turda cagrilir, bloklamaz

  bool pilOlculuyor();      // false: pil takili degil ya da olcum kablosu kopuk
  float pilVoltaj();        // filtrelenmis pil voltaji (V)
  uint8_t pilYuzde();       // yaklasik doluluk (%0-100)
  bool pilZayif();          // yuzde PIL_ZAYIF_YUZDE ve alti

  bool sebekeVar();         // adaptor takili mi (TP4056 girisi)
  float sebekeVoltaj();     // bolucu ciktisi (V), test icin

  Olay olayAl();            // son olayi bir kez dondurur, sonra YOK
}