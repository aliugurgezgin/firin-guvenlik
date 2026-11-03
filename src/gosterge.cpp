#include "gosterge.h"
#include "config.h"

namespace {
  bool yanipSon(unsigned long aralikMs) {
    return (millis() / aralikMs) % 2 == 0;  // aralik kadar yanik, aralik kadar sonuk
  }

  void ledler(bool yesil, bool sari, bool kirmizi) {
    digitalWrite(PIN_LED_YESIL,   yesil   ? HIGH : LOW);
    digitalWrite(PIN_LED_SARI,    sari    ? HIGH : LOW);
    digitalWrite(PIN_LED_KIRMIZI, kirmizi ? HIGH : LOW);
  }
}

namespace Gosterge {

void baslat() {
  pinMode(PIN_LED_YESIL,   OUTPUT);
  pinMode(PIN_LED_SARI,    OUTPUT);
  pinMode(PIN_LED_KIRMIZI, OUTPUT);
  pinMode(PIN_DAHILI_LED,  OUTPUT);

  // Acilista LED testi: hepsi yarim saniye yanar (bozuk LED'i hemen gorursun)
  ledler(true, true, true);
  digitalWrite(PIN_DAHILI_LED, HIGH);
  delay(500);
  ledler(false, false, false);
  digitalWrite(PIN_DAHILI_LED, LOW);
}

void guncelle(AlarmSeviyesi s) {
  switch (s) {
    case AlarmSeviyesi::NORMAL:  ledler(true,  false, false);           break;
    case AlarmSeviyesi::DIKKAT:  ledler(false, true,  false);           break;
    case AlarmSeviyesi::TEHLIKE: ledler(false, false, yanipSon(500));   break;
    case AlarmSeviyesi::ACIL:    ledler(false, false, yanipSon(100));   break;
  }
  // Karttaki mavi LED: alarm varken kirmizi ile birlikte yanar
  bool alarmVar = s >= AlarmSeviyesi::TEHLIKE;
  digitalWrite(PIN_DAHILI_LED, alarmVar && yanipSon(s == AlarmSeviyesi::ACIL ? 100 : 500) ? HIGH : LOW);
}

} // namespace Gosterge