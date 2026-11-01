#include <Arduino.h>
#include "config.h"
#include "profiller.h"
#include "sensor_verisi.h"
#include "simulasyon.h"
#include "alarm.h"

const Profil* aktifProfil = &profilGetir(VARSAYILAN_PROFIL);
SensorVerisi veri;
AlarmDurumu  durum;

void veriYazdir(const SensorVerisi& v, const AlarmDurumu& d) {
  Serial.printf("CO: %6.1f ppm | Yanici: %5.1f %%LEL | Baca: %5.1f C | Su: %s => %-7s %s\n",
                v.coPpm, v.yaniciLel, v.bacaC,
                v.suVar ? "VAR" : "yok",
                Alarm::seviyeAdi(d.seviye), Alarm::turAdi(d.tur));
}

void degisiklikYazdir(const AlarmDurumu& d) {
  Serial.printf("\n*** ALARM: %s - %s | Fan: %s | Vana: %s | Siren: %s ***\n\n",
                Alarm::seviyeAdi(d.seviye), Alarm::turAdi(d.tur),
                d.tepki.fan       ? "ACIK"    : "kapali",
                d.tepki.vanaKapat ? "KAPATILDI" : "acik",
                d.tepki.siren     ? "CALIYOR" : "sessiz");
}

// Kartin uzerindeki LED alarm seviyesini gosterir:
// NORMAL sonuk, DIKKAT yavas, TEHLIKE hizli, ACIL cok hizli yanip soner
void ledGuncelle(AlarmSeviyesi s) {
  static unsigned long sonDegisim = 0;
  static bool yanik = false;

  unsigned long aralik;
  switch (s) {
    case AlarmSeviyesi::DIKKAT:  aralik = 1000; break;
    case AlarmSeviyesi::TEHLIKE: aralik = 250;  break;
    case AlarmSeviyesi::ACIL:    aralik = 80;   break;
    default:
      digitalWrite(PIN_DAHILI_LED, LOW);
      yanik = false;
      return;
  }
  if (millis() - sonDegisim >= aralik) {
    sonDegisim = millis();
    yanik = !yanik;
    digitalWrite(PIN_DAHILI_LED, yanik ? HIGH : LOW);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(PIN_DAHILI_LED, OUTPUT);

  Serial.printf("\nFirin Guvenlik Sistemi v%s\n", FIRMWARE_SURUM);
  Serial.printf("Mod: %s | Profil: %s\n",
                SIMULASYON_MODU ? "SIMULASYON" : "GERCEK SENSOR", aktifProfil->ad);

  if (SIMULASYON_MODU) {
    Simulasyon::baslat();
    Simulasyon::menuYazdir();
  }
}

void loop() {
  if (SIMULASYON_MODU) {
    Simulasyon::komutKontrol();
  }

  static unsigned long sonOkuma = 0;
  if (millis() - sonOkuma >= SENSOR_OKUMA_MS) {
    sonOkuma = millis();

    if (SIMULASYON_MODU) {
      veri = Simulasyon::oku();
    }
    // Gercek sensor okuma, parcalar gelince buraya eklenecek

    AlarmDurumu yeni = Alarm::degerlendir(veri, *aktifProfil);
    if (yeni.seviye != durum.seviye || yeni.tur != durum.tur) {
      degisiklikYazdir(yeni);
    }
    durum = yeni;
    veriYazdir(veri, durum);
  }

  ledGuncelle(durum.seviye);  // her dongude cagrilir, beklemeden calisir
}