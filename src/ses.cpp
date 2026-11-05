#include "ses.h"
#include "config.h"

namespace {
  unsigned int  calanFrekans  = 0;     // su an calan ton (0 = sessiz)
  AlarmSeviyesi oncekiSeviye  = AlarmSeviyesi::NORMAL;
  bool          dingDongCaliyor = false;
  unsigned long dingDongBaslangic = 0;

  // Sadece frekans degisince tone() cagrilir (her dongude cagirmak gereksiz)
  void frekansAyarla(unsigned int hz) {
    if (hz == calanFrekans) return;
    if (hz == 0) noTone(PIN_SES_DAC);
    else         tone(PIN_SES_DAC, hz);
    calanFrekans = hz;
  }
}

namespace Ses {

void baslat() {
  tone(PIN_SES_DAC, 660); delay(150);
  tone(PIN_SES_DAC, 880); delay(200);
  noTone(PIN_SES_DAC);
}

void guncelle(AlarmSeviyesi s, bool sirenCaliyor) {
  // NORMAL'den DIKKAT'e gecince bir kez ding-dong
  if (s == AlarmSeviyesi::DIKKAT && oncekiSeviye == AlarmSeviyesi::NORMAL) {
    dingDongCaliyor   = true;
    dingDongBaslangic = millis();
  }
  oncekiSeviye = s;

  unsigned long t = millis();
  unsigned int hz = 0;

  if (sirenCaliyor) {
    dingDongCaliyor = false;
    if (s == AlarmSeviyesi::ACIL) {
      // 1 saniyede 600'den 1400 Hz'e cikar, sonra basa doner
      hz = 600 + (t % 1000) * 800 / 1000;
      hz = hz / 25 * 25;                 // 25 Hz adimlarla (gereksiz cagriyi azaltir)
    } else {
      hz = ((t / 400) % 2 == 0) ? 800 : 600;
    }
  } else if (dingDongCaliyor) {
    unsigned long gecen = t - dingDongBaslangic;
    if      (gecen < 200) hz = 880;
    else if (gecen < 500) hz = 660;
    else    dingDongCaliyor = false;
  }

  frekansAyarla(hz);
}

} // namespace Ses