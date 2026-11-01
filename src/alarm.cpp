#include "alarm.h"
#include "config.h"

namespace {
  // Her olcumun bir onceki seviyesi (histerezis icin hatirlanir)
  AlarmSeviyesi oncekiCo     = AlarmSeviyesi::NORMAL;
  AlarmSeviyesi oncekiYanici = AlarmSeviyesi::NORMAL;
  AlarmSeviyesi oncekiBaca   = AlarmSeviyesi::NORMAL;

  float esikDegeri(const EsikDegerleri& e, AlarmSeviyesi s) {
    switch (s) {
      case AlarmSeviyesi::DIKKAT:  return e.dikkat;
      case AlarmSeviyesi::TEHLIKE: return e.tehlike;
      case AlarmSeviyesi::ACIL:    return e.acil;
      default:                     return 0;
    }
  }

  // Bir olcumu profil esikleriyle karsilastirip seviyesini bulur.
  // Yukselis aninda olur; dusus icin deger esigin %90'inin altina inmeli.
  AlarmSeviyesi seviyeBul(float deger, const EsikDegerleri& e, AlarmSeviyesi& onceki) {
    AlarmSeviyesi yeni = AlarmSeviyesi::NORMAL;
    if      (deger >= e.acil)    yeni = AlarmSeviyesi::ACIL;
    else if (deger >= e.tehlike) yeni = AlarmSeviyesi::TEHLIKE;
    else if (deger >= e.dikkat)  yeni = AlarmSeviyesi::DIKKAT;

    if (yeni < onceki && deger >= esikDegeri(e, onceki) * HISTEREZIS) {
      yeni = onceki;  // henuz yeterince dusmedi, seviyeyi koru
    }
    onceki = yeni;
    return yeni;
  }

  AlarmSeviyesi enYuksek(AlarmSeviyesi a, AlarmSeviyesi b) {
    return a > b ? a : b;
  }

  Tepki tepkiBelirle(const AlarmDurumu& d) {
    Tepki t = {false, false, false};
    bool tehlikeVeUstu = d.seviye >= AlarmSeviyesi::TEHLIKE;

    switch (d.tur) {
      case TehlikeTuru::KARBONMONOKSIT:
        t.fan   = true;            // CO'yu disari at
        t.siren = tehlikeVeUstu;
        break;
      case TehlikeTuru::YANICI_GAZ:
        t.vanaKapat = true;        // gazi kes
        t.fan       = false;       // fan kivilcim cikarabilir: CALISMAZ
        t.siren     = tehlikeVeUstu;
        break;
      case TehlikeTuru::DUMAN_YANGIN:
        t.vanaKapat = true;
        t.fan       = false;       // atese hava basmamak icin
        t.siren     = true;
        break;
      case TehlikeTuru::ASIRI_SICAKLIK:
        t.siren = tehlikeVeUstu;
        break;
      case TehlikeTuru::SU_SIZINTISI:
      case TehlikeTuru::YOK:
        break;
    }
    if (d.seviye == AlarmSeviyesi::ACIL) t.siren = true;
    return t;
  }
}

namespace Alarm {

AlarmDurumu degerlendir(const SensorVerisi& v, const Profil& p) {
  AlarmSeviyesi co     = seviyeBul(v.coPpm,     p.co,     oncekiCo);
  AlarmSeviyesi yanici = seviyeBul(v.yaniciLel, p.yanici, oncekiYanici);
  AlarmSeviyesi baca   = seviyeBul(v.bacaC,     p.baca,   oncekiBaca);

  AlarmDurumu d;

  // 1) Gaz ayirt etme: hangi sensor(ler) normalin ustunde?
  bool coVar     = co     > AlarmSeviyesi::NORMAL;
  bool yaniciVar = yanici > AlarmSeviyesi::NORMAL;

  if (coVar && yaniciVar) {
    d.tur    = TehlikeTuru::DUMAN_YANGIN;
    d.seviye = enYuksek(enYuksek(co, yanici), AlarmSeviyesi::TEHLIKE); // en az TEHLIKE
  } else if (coVar) {
    d.tur    = TehlikeTuru::KARBONMONOKSIT;
    d.seviye = co;
  } else if (yaniciVar) {
    d.tur    = TehlikeTuru::YANICI_GAZ;
    d.seviye = yanici;
  }

  // 2) Baca sicakligi: gazdan daha yuksek bir tehlikeyse o one cikar
  if (baca > d.seviye) {
    d.tur    = TehlikeTuru::ASIRI_SICAKLIK;
    d.seviye = baca;
  }

  // 3) Su sizintisi: baska tehlike yoksa DIKKAT olarak bildirilir
  if (p.suSensoru && v.suVar && d.seviye == AlarmSeviyesi::NORMAL) {
    d.tur    = TehlikeTuru::SU_SIZINTISI;
    d.seviye = AlarmSeviyesi::DIKKAT;
  }

  d.tepki = tepkiBelirle(d);
  return d;
}

const char* seviyeAdi(AlarmSeviyesi s) {
  switch (s) {
    case AlarmSeviyesi::NORMAL:  return "NORMAL";
    case AlarmSeviyesi::DIKKAT:  return "DIKKAT";
    case AlarmSeviyesi::TEHLIKE: return "TEHLIKE";
    case AlarmSeviyesi::ACIL:    return "ACIL";
  }
  return "?";
}

const char* turAdi(TehlikeTuru t) {
  switch (t) {
    case TehlikeTuru::YOK:            return "-";
    case TehlikeTuru::KARBONMONOKSIT: return "Karbonmonoksit";
    case TehlikeTuru::YANICI_GAZ:     return "Yanici gaz";
    case TehlikeTuru::DUMAN_YANGIN:   return "Duman / yangin";
    case TehlikeTuru::ASIRI_SICAKLIK: return "Asiri baca sicakligi";
    case TehlikeTuru::SU_SIZINTISI:   return "Su sizintisi";
  }
  return "?";
}

} // namespace Alarm