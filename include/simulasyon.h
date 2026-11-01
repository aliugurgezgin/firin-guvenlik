#pragma once
#include <Arduino.h>
#include "sensor_verisi.h"

// Test edilebilecek durumlar. Seri porttan rakamla secilir.
enum class Senaryo : uint8_t {
  FIRIN_KAPALI,      // 0
  FIRIN_YAKILIYOR,   // 1
  NORMAL_CALISMA,    // 2
  BACA_TIKANIKLIGI,  // 3
  DOGALGAZ_KACAGI,   // 4
  YANGIN_DUMAN,      // 5
  SU_SIZINTISI,      // 6
  KAPI_ACIK,         // 7
  ADET               // senaryo sayisi (senaryo degil)
};

namespace Simulasyon {
  void baslat();
  void senaryoSec(Senaryo s);
  Senaryo aktifSenaryo();
  const char* senaryoAdi(Senaryo s);
  SensorVerisi oku();     // degerler hedefe dogru yavas yavas ilerler
  void komutKontrol();    // seri porttan gelen rakami okur
  void menuYazdir();
}