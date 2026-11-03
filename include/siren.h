#pragma once
#include <Arduino.h>
#include "alarm.h"

// Buzzer'i alarm durumuna gore calar:
//   TEHLIKE : kisa bip, uzun ara (bip ..... bip .....)
//   ACIL    : hizli kesintisiz (bip bip bip bip)
// Butonla susturulabilir; seviye yukselirse susturma iptal olur.
namespace Siren {
  void baslat();
  void guncelle(const AlarmDurumu& d);  // her dongude cagrilir, beklemeden calisir
  void sustur(AlarmSeviyesi suankiSeviye);
  bool caliyor();                       // siren su an aktif mi (susturulmamis)
}