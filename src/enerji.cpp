#include "enerji.h"
#include "config.h"

namespace Enerji {

namespace {
  unsigned long sonOkuma = 0;
  float voltaj = 0.0f;
  bool ilkOkuma = true;

  // Li-ion bosalma egrisi (yaklasik, yuk altinda): voltaj -> yuzde
  struct Nokta { float v; uint8_t yuzde; };
  const Nokta EGRI[] = {
    {4.20f, 100}, {4.10f, 90}, {4.00f, 78}, {3.90f, 63}, {3.80f, 48},
    {3.70f, 32},  {3.60f, 18}, {3.50f, 8},  {3.40f, 3},  {3.30f, 0}
  };
  const uint8_t EGRI_ADET = sizeof(EGRI) / sizeof(EGRI[0]);

  float olc() {
    uint32_t toplam = 0;
    for (uint8_t i = 0; i < PIL_ORNEK; i++) toplam += analogReadMilliVolts(PIN_PIL);
    return (toplam / (float)PIL_ORNEK) * PIL_BOLUCU_CARPAN / 1000.0f;
  }
}

void baslat() {
  voltaj = olc();
  ilkOkuma = false;
  sonOkuma = millis();
}

void guncelle() {
  if (millis() - sonOkuma < PIL_OKUMA_MS) return;
  sonOkuma = millis();

  float yeni = olc();
  if (ilkOkuma || yeni < PIL_YOK_V || voltaj < PIL_YOK_V) {
    voltaj = yeni;                     // pil yeni takildi/cikarildi: filtreyi bekleme
    ilkOkuma = false;
  } else {
    voltaj += PIL_FILTRE * (yeni - voltaj);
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

}