#include "sensorler.h"
#include "config.h"
#include <math.h>

namespace Sensorler {

void baslat() {
  analogReadResolution(12);  // 0-4095
}

bool bacaSicakligiOku(float& sicaklikC) {
  // 1) Gerilimi oku (birkac olcumun ortalamasi)
  uint32_t toplam = 0;
  for (uint8_t i = 0; i < NTC_ORNEK; i++) {
    toplam += analogReadMilliVolts(PIN_NTC);
  }
  float mV = toplam / (float)NTC_ORNEK;

  // 2) Baglanti kontrolu
  //    NTC yoksa pin 3.3 V'a cekilir; kisa devrede 0 V'a yakin olur.
  if (mV > NTC_VCC_MV - 50 || mV < 20) {
    return false;
  }

  // 3) Gerilim bolucuden NTC direncini bul
  //    V = Vcc * Rntc / (Rseri + Rntc)  =>  Rntc = Rseri * V / (Vcc - V)
  float rNtc = NTC_SERI_DIRENC * mV / (NTC_VCC_MV - mV);

  // 4) Beta denklemiyle sicaklik: 1/T = 1/T25 + ln(R/R25) / B  (Kelvin)
  const float T25 = 298.15f;
  float kelvin = 1.0f / (1.0f / T25 + logf(rNtc / NTC_R25) / NTC_BETA);
  sicaklikC = kelvin - 273.15f;
  return true;
}

} // namespace Sensorler