#pragma once
#include <Arduino.h>
#include "alarm.h"

// Hoparlorden (PAM8403 uzerinden) uyari sesleri:
//   Acilis       : iki notali "sistem hazir" sesi
//   DIKKAT'e gecis: bir kez "ding-dong"
//   TEHLIKE      : iki tonlu itfaiye sireni (800 / 600 Hz)
//   ACIL         : yukselip alcalan siren (600 -> 1400 Hz)
// Siren susturulunca hoparlor de susar.
namespace Ses {
  void baslat();
  void guncelle(AlarmSeviyesi s, bool sirenCaliyor);  // her dongude cagrilir
}