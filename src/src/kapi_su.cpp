#include "kapi_su.h"
#include "config.h"

namespace KapiSu {

namespace {
  // Kapi
  bool kapiKararli = false;
  bool kapiHam = false;
  unsigned long kapiDegisimZamani = 0;

  // Su: besleme kapali bekle -> besleme acik otur -> olc, kapat
  enum class SuFaz : uint8_t { BEKLE, OTURMA };
  SuFaz suFaz = SuFaz::BEKLE;
  unsigned long suZaman = 0;
  uint16_t sonSuMv = 0;
  bool suDurumu = false;

  bool kapiAcikOku() {
    return digitalRead(PIN_KAPI) != KAPI_KAPALI_SEVIYE;
  }
}

void baslat() {
  pinMode(PIN_KAPI, INPUT_PULLUP);
  pinMode(PIN_SU_BESLEME, OUTPUT);
  digitalWrite(PIN_SU_BESLEME, LOW);   // sensor bosta enerjisiz (korozyon olmasin)

  kapiHam = kapiKararli = kapiAcikOku();
  kapiDegisimZamani = millis();
  suZaman = millis();
}

void guncelle() {
  unsigned long simdi = millis();

  // --- Kapi: durum KAPI_DEBOUNCE_MS boyunca degismezse kabul et ---
  bool okunan = kapiAcikOku();
  if (okunan != kapiHam) {
    kapiHam = okunan;
    kapiDegisimZamani = simdi;
  } else if (kapiHam != kapiKararli && simdi - kapiDegisimZamani >= KAPI_DEBOUNCE_MS) {
    kapiKararli = kapiHam;
  }

  // --- Su: saniyede bir kisa sure besle, olc, kapat ---
  switch (suFaz) {
    case SuFaz::BEKLE:
      if (simdi - suZaman >= SU_OKUMA_MS) {
        digitalWrite(PIN_SU_BESLEME, HIGH);
        suZaman = simdi;
        suFaz = SuFaz::OTURMA;
      }
      break;

    case SuFaz::OTURMA:
      if (simdi - suZaman >= SU_OTURMA_MS) {
        uint32_t toplam = 0;
        for (uint8_t i = 0; i < SU_ORNEK; i++) toplam += analogReadMilliVolts(PIN_SU);
        digitalWrite(PIN_SU_BESLEME, LOW);
        sonSuMv = toplam / SU_ORNEK;

        if (!suDurumu && sonSuMv >= SU_ESIK_MV)      suDurumu = true;
        else if (suDurumu && sonSuMv <= SU_BIRAK_MV) suDurumu = false;

        suZaman = simdi;
        suFaz = SuFaz::BEKLE;
      }
      break;
  }
}

bool kapiAcik()  { return kapiKararli; }
bool suVar()     { return suDurumu; }
uint16_t suMv()  { return sonSuMv; }

}