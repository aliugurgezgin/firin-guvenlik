#include <Arduino.h>
#include "config.h"
#include "profiller.h"
#include "sensor_verisi.h"
#include "simulasyon.h"
#include "alarm.h"
#include "firin.h"

const Profil* aktifProfil = &profilGetir(VARSAYILAN_PROFIL);
SensorVerisi veri;
AlarmDurumu  durum;
Teshis       teshis = Teshis::YOK;

void veriYazdir(const SensorVerisi& v, const AlarmDurumu& d) {
  Serial.printf("CO: %6.1f | Yanici: %5.1f | Baca: %5.1f C (%+6.1f C/dk) | Firin: %-9s => %-7s %s\n",
                v.coPpm, v.yaniciLel, v.bacaC, Firin::egim(),
                Firin::durumAdi(Firin::durum()),
                Alarm::seviyeAdi(d.seviye), Alarm::turAdi(d.tur));
}

void alarmYazdir(const AlarmDurumu& d, Teshis t) {
  Serial.printf("\n*** ALARM: %s - %s | Fan: %s | Vana: %s | Siren: %s ***\n",
                Alarm::seviyeAdi(d.seviye), Alarm::turAdi(d.tur),
                d.tepki.fan       ? "ACIK"      : "kapali",
                d.tepki.vanaKapat ? "KAPATILDI" : "acik",
                d.tepki.siren     ? "CALIYOR"   : "sessiz");
  if (t != Teshis::YOK) {
    Serial.printf("*** TESHIS: %s ***\n", Firin::teshisMetni(t));
  }
  Serial.println();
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

    // 1) Firinin durumu (baca sicakligindan)
    FirinDurumu oncekiFirin = Firin::durum();
    Firin::guncelle(veri.bacaC);
    if (Firin::durum() != oncekiFirin) {
      Serial.printf("\n>>> Firin durumu: %s -> %s\n\n",
                    Firin::durumAdi(oncekiFirin), Firin::durumAdi(Firin::durum()));
    }

    // 2) Alarm seviyesi ve gaz turu, 3) nedeni (teshis)
    AlarmDurumu yeni       = Alarm::degerlendir(veri, *aktifProfil);
    Teshis      yeniTeshis = Firin::teshisKoy(yeni);

    if (yeni.seviye != durum.seviye || yeni.tur != durum.tur || yeniTeshis != teshis) {
      alarmYazdir(yeni, yeniTeshis);
    }
    durum  = yeni;
    teshis = yeniTeshis;
    veriYazdir(veri, durum);
  }

  ledGuncelle(durum.seviye);  // her dongude cagrilir, beklemeden calisir
}