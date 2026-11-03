#pragma once
#include <Arduino.h>
#include "alarm.h"

// LED'lerle alarm seviyesini gosterir:
//   NORMAL  : yesil yanar
//   DIKKAT  : sari yanar
//   TEHLIKE : kirmizi yavas yanip soner
//   ACIL    : kirmizi hizli yanip soner
namespace Gosterge {
  void baslat();
  void guncelle(AlarmSeviyesi s);  // her dongude cagrilir, beklemeden calisir
}