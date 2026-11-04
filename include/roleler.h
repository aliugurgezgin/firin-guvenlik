#pragma once
#include <Arduino.h>
#include "alarm.h"

// Role 1: havalandirma fani
// Role 2: gaz vanasi kapatma sinyali (prototipte rolenin kendisi + LED'i)
//
// GUVENLIK: Vana bir kez kapandiysa alarm bitse bile KENDILIGINDEN ACILMAZ.
// Ancak bir kisi butona uzun basarak acabilir (ve o an gaz yoksa).
namespace Roleler {
  void baslat();
  void guncelle(const Tepki& t);   // her sensor okumasinda cagrilir
  bool fanAcik();
  bool vanaKapali();
  bool vanaAc(bool gazVar);        // basariliysa true
}
