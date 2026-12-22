#pragma once
#include "alarm.h"

// Calisan rozetine alarm seviyesini kablosuz (ESP-NOW) yayinlar
namespace Rozet {
  void baslat();                          // Wi-Fi acildiktan SONRA cagrilir
  void guncelle(AlarmSeviyesi seviye);    // loop'ta her turda cagrilir, bloklamaz
}