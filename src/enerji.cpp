#include "enerji.h"
#include "config.h"

namespace Enerji {

namespace {
  unsigned long sonOkuma = 0;
  float voltaj = 0.0f;
  bool ilkOkuma = true;

  // Sebeke
  float sebekeV = 0.0f;
  bool sebeke = true;              // kararli durum
  bool sebekeAday = true;          // olcumun gosterdigi durum
  unsigned long adayZamani = 0;

  bool zayifBildirildi = false;
  Olay bekleyenOlay = Olay::YOK;

  // Li-ion bosalma egrisi (yaklasik, yuk altinda): voltaj -> yuzde
  struct Nokta { float v; uint8_t yuzde; };
  const Nokta EGRI[] = {
    {4.20f, 100}, {4.10f, 90}, {4.00f, 78}, {3.90f, 63}, {3.80f, 48},
    {3.70f, 32},  {3.60f, 18}, {3.50f, 8},  {3.40f, 3},  {3.30f, 0}
  };
  const uint8_t EGRI_ADET = sizeof(EGRI) / sizeof(EGRI[0]);

  float ortalamaV(uint8_t pin, uint8_t ornek) {
    uint32_t toplam = 0;
    for (uint8_t i = 0; i < ornek; i++) toplam += analogReadMilliVolts(pin);
    return (toplam / (float)ornek) / 1000.0f;
  }

  float pilOlc() { return ortalamaV(PIN_PIL, PIL_ORNEK) * PIL_BOLUCU_CARPAN; }

  void sebekeGuncelle(unsigned long simdi) {
    sebekeV = ortalamaV(PIN_SEBEKE, 8);
    // Histerezis: arada kalan degerlerde eski karar korunur
    if (sebekeV >= SEBEKE_VAR_V)      sebekeAday = true;
    else if (sebekeV <= SEBEKE_YOK_V) sebekeAday = false;

    if (sebekeAday == sebeke) { adayZamani = simdi; return; }
    if (simdi - adayZamani >= SEBEKE_ONAY_MS) {
      sebeke = sebekeAday;
      bekleyenOlay = sebeke ? Olay::ELEKTRIK_GELDI : Olay::ELEKTRIK_KESILDI;
      if (sebeke) zayifBildirildi = false;
    }
  }
}

void baslat() {
  voltaj = pilOlc();
  ilkOkuma = false;
  sebekeV = ortalamaV(PIN_SEBEKE, 8);
  sebeke = sebekeAday = (sebekeV >= SEBEKE_VAR_V);   // acilista olay uretme
  adayZamani = sonOkuma = millis();
}

void guncelle() {
  unsigned long simdi = millis();
  if (simdi - sonOkuma < PIL_OKUMA_MS) return;
  sonOkuma = simdi;

  float yeni = pilOlc();
  if (ilkOkuma || yeni < PIL_YOK_V || voltaj < PIL_YOK_V) {
    voltaj = yeni;                     // pil yeni takildi/cikarildi: filtreyi bekleme
    ilkOkuma = false;
  } else {
    voltaj += PIL_FILTRE * (yeni - voltaj);
  }

  sebekeGuncelle(simdi);

  // Pildeyken pil zayifladiysa bir kez haber ver
  if (!sebeke && pilZayif() && !zayifBildirildi && bekleyenOlay == Olay::YOK) {
    zayifBildirildi = true;
    bekleyenOlay = Olay::PIL_ZAYIF;
  }
}

bool pilOlculuyor() { return voltaj >= PIL_YOK_V; }
float pilVoltaj()   { return voltaj; }

uint8_t pilYuzde() {
  if (!pilOlculuyor()) return 0;
  if (voltaj >= EGRI[0].v) return 100;
  for (uint8_t i = 1; i < EGRI_ADET; i++) {
    if (voltaj >= EGRI[i].v) {         // iki nokta arasinda dogrusal
      const Nokta& ust = EGRI[i - 1];
      const Nokta& alt = EGRI[i];
      float oran = (voltaj - alt.v) / (ust.v - alt.v);
      return (uint8_t)(alt.yuzde + oran * (ust.yuzde - alt.yuzde) + 0.5f);
    }
  }
  return 0;
}

bool pilZayif() { return pilOlculuyor() && pilYuzde() <= PIL_ZAYIF_YUZDE; }

bool sebekeVar()     { return sebeke; }
float sebekeVoltaj() { return sebekeV; }

Olay olayAl() {
  Olay o = bekleyenOlay;
  bekleyenOlay = Olay::YOK;
  return o;
}

}