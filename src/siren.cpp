#include "siren.h"
#include "config.h"

namespace {
  bool          aktif            = false;
  bool          susturuldu       = false;
  unsigned long susturmaBaslangic = 0;
  AlarmSeviyesi susturulanSeviye = AlarmSeviyesi::NORMAL;

  void buzzer(bool acik) {
    digitalWrite(PIN_BUZZER, acik ? HIGH : LOW);
  }
}

namespace Siren {

void baslat() {
  pinMode(PIN_BUZZER, OUTPUT);
  buzzer(true);   // acilista kisa bir bip: buzzer'in calistigini gosterir
  delay(100);
  buzzer(false);
}

void sustur(AlarmSeviyesi suankiSeviye) {
  susturuldu        = true;
  susturmaBaslangic = millis();
  susturulanSeviye  = suankiSeviye;
}

bool caliyor() { return aktif; }

void guncelle(const AlarmDurumu& d) {
  // Siren gerekmiyorsa sus ve susturmayi sifirla
  if (!d.tepki.siren) {
    aktif = false;
    susturuldu = false;
    buzzer(false);
    return;
  }

  // Susturma: sure dolana kadar, seviye yukselmedikce gecerli
  if (susturuldu) {
    bool sureDoldu   = millis() - susturmaBaslangic >= SIREN_SUSTURMA_MS;
    bool seviyeArtti = d.seviye > susturulanSeviye;
    if (sureDoldu || seviyeArtti) {
      susturuldu = false;
    } else {
      aktif = false;
      buzzer(false);
      return;
    }
  }

  aktif = true;
  unsigned long t = millis();
  if (d.seviye == AlarmSeviyesi::ACIL) {
    buzzer((t / 150) % 2 == 0);          // 150 ms acik, 150 ms kapali
  } else {
    buzzer((t % 1000) < 200);            // 200 ms acik, 800 ms kapali
  }
}

} // namespace Siren