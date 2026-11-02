#pragma once
#include <Arduino.h>
#include "alarm.h"

enum class FirinDurumu : uint8_t { KAPALI, YAKILIYOR, NORMAL, SONUYOR };

// Alarmin olasi nedeni
enum class Teshis : uint8_t {
  YOK,
  BACA_TIKANIKLIGI,   // firin calisirken CO: baca cekmiyor
  EKSIK_YANMA,        // yakma sirasinda CO
  DIS_KAYNAKLI_CO,    // firin kapali ama CO var
  ATESLEME_HATASI,    // yakma sirasinda yanici gaz: alev tutmuyor
  HAT_KACAGI,         // vana / tesisat / brulor kacagi
  YANGIN_SUPHESI,
  BACA_ASIRI_ISINMA
};

namespace Firin {
  void guncelle(float bacaC);   // her sensor okumasinda (saniyede bir) cagrilir
  FirinDurumu durum();
  float egim();                 // baca sicakliginin degisim hizi, C/dk
  Teshis teshisKoy(const AlarmDurumu& a);
  const char* durumAdi(FirinDurumu d);
  const char* teshisMetni(Teshis t);
}