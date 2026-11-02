#include "simulasyon.h"

namespace {
  // Her senaryonun "varmak istedigi" degerler
  struct Hedef {
    const char* ad;
    float co, yanici, baca;
    bool su, kapi;
  };

  // Sira, Senaryo enum'undaki sirayla AYNI olmali
    const Hedef HEDEFLER[] = {
    { "Firin kapali",       2,   0,  25, false, false },
    { "Firin yakiliyor",   15,   2, 100, false, false },
    { "Normal calisma",     5,   0, 130, false, false },
    { "Baca tikanikligi", 120,   1,  70, false, false }, // baca soguk, CO yuksek
    { "Dogalgaz kacagi",    3,  45,  25, false, false }, // sadece MQ-2 yukselir
    { "Yangin / duman",   150,  30, 260, false, false }, // ikisi birden yukselir
    { "Su sizintisi",       5,   0, 130, true,  false },
    { "Kapi acik",          5,   0, 130, false, true  },
  };

  constexpr float YAKLASMA_HIZI = 0.08f; // her okumada farkin %8'i kapanir

  Senaryo aktif = Senaryo::FIRIN_KAPALI;
  SensorVerisi anlik;   // su anki sahte degerler

  // Gercek sensorler gibi kucuk dalgalanma ekler: -genlik ... +genlik
  float gurultu(float genlik) {
    return random(-100, 101) / 100.0f * genlik;
  }

  float yaklas(float deger, float hedef, float genlik) {
    deger += (hedef - deger) * YAKLASMA_HIZI + gurultu(genlik);
    return deger < 0 ? 0 : deger;
  }
}

namespace Simulasyon {

void baslat() {
  randomSeed(esp_random());
  senaryoSec(Senaryo::FIRIN_KAPALI);
  anlik.coPpm = 2;
  anlik.yaniciLel = 0;
  anlik.bacaC = 25;
}

void senaryoSec(Senaryo s) {
  aktif = s;
  Serial.printf("\n>>> Senaryo: %s\n\n", senaryoAdi(s));
}

Senaryo aktifSenaryo() { return aktif; }

const char* senaryoAdi(Senaryo s) {
  return HEDEFLER[static_cast<uint8_t>(s)].ad;
}

SensorVerisi oku() {
  const Hedef& h = HEDEFLER[static_cast<uint8_t>(aktif)];
  anlik.coPpm     = yaklas(anlik.coPpm,     h.co,     0.5f);
  anlik.yaniciLel = yaklas(anlik.yaniciLel, h.yanici, 0.2f);
  anlik.bacaC     = yaklas(anlik.bacaC,     h.baca,   0.5f);
  anlik.suVar     = h.su;
  anlik.kapiAcik  = h.kapi;
  return anlik;
}

void menuYazdir() {
  Serial.println("\n===== SENARYO MENUSU =====");
  for (uint8_t i = 0; i < static_cast<uint8_t>(Senaryo::ADET); i++) {
    Serial.printf("  %u - %s\n", i, HEDEFLER[i].ad);
  }
  Serial.println("  m - Menuyu tekrar goster");
  Serial.println("==========================");
}

void komutKontrol() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c < '0' + static_cast<uint8_t>(Senaryo::ADET)) {
      senaryoSec(static_cast<Senaryo>(c - '0'));
    } else if (c == 'm' || c == 'M') {
      menuYazdir();
    }
    // Enter, bosluk gibi diger karakterler yok sayilir
  }
}

} // namespace Simulasyon