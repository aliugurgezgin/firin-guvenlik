#pragma once
#include <Arduino.h>
#include "sensor_verisi.h"
#include "profiller.h"

enum class AlarmSeviyesi : uint8_t { NORMAL, DIKKAT, TEHLIKE, ACIL };

enum class TehlikeTuru : uint8_t {
  YOK,
  KARBONMONOKSIT,   // sadece MQ-7 yuksek
  YANICI_GAZ,       // sadece MQ-2 yuksek
  DUMAN_YANGIN,     // ikisi birden yuksek
  ASIRI_SICAKLIK,   // baca cok sicak
  SU_SIZINTISI
};

// Sistemin alarm durumuna gore yapmasi gerekenler
struct Tepki {
  bool fan;        // havalandirma fani
  bool vanaKapat;  // gaz vanasini kapat
  bool siren;      // buzzer + sesli uyari
};

struct AlarmDurumu {
  AlarmSeviyesi seviye = AlarmSeviyesi::NORMAL;
  TehlikeTuru   tur    = TehlikeTuru::YOK;
  Tepki         tepki  = {false, false, false};
};

namespace Alarm {
  AlarmDurumu degerlendir(const SensorVerisi& v, const Profil& p);
  const char* seviyeAdi(AlarmSeviyesi s);
  const char* turAdi(TehlikeTuru t);
}