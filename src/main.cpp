#include <Arduino.h>
#include "config.h"
#include "profiller.h"
#include "sensor_verisi.h"
#include "simulasyon.h"
#include "alarm.h"
#include "firin.h"
#include "gosterge.h"
#include "siren.h"
#include "sensorler.h"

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

// Butona yeni basildiysa true doner (bir basis = bir kez true).
// Buton GPIO ile GND arasinda; basilinca pin LOW olur.
bool butonBasildi() {
  static bool oncekiKararli = HIGH;
  static bool sonOkunan     = HIGH;
  static unsigned long sonDegisim = 0;

  bool okunan = digitalRead(PIN_BUTON);
  if (okunan != sonOkunan) {          // temas sicriyor olabilir, zamani baslat
    sonOkunan  = okunan;
    sonDegisim = millis();
  }
  if (millis() - sonDegisim >= BUTON_DEBOUNCE_MS && okunan != oncekiKararli) {
    oncekiKararli = okunan;
    return okunan == LOW;             // sadece basma anini say, birakmayi degil
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(PIN_BUTON, INPUT_PULLUP);
  Gosterge::baslat();
  Siren::baslat();
  Sensorler::baslat();

  Serial.printf("\nFirin Guvenlik Sistemi v%s\n", FIRMWARE_SURUM);
  Serial.printf("Mod: %s | Profil: %s\n",
                SIMULASYON_MODU ? "SIMULASYON" : "GERCEK SENSOR", aktifProfil->ad);
  if (GERCEK_NTC) {
    Serial.println("Baca sicakligi: GERCEK NTC (diger degerler simulasyon)");
  }

  if (SIMULASYON_MODU) {
    Simulasyon::baslat();
    Simulasyon::menuYazdir();
  }
}

void loop() {
  if (SIMULASYON_MODU) {
    Simulasyon::komutKontrol();
  }

  // Buton: siren caliyorsa susturur; calmiyorsa (simulasyonda) sonraki senaryo
  if (butonBasildi()) {
    if (Siren::caliyor()) {
      Siren::sustur(durum.seviye);
      Serial.println("\n[Buton] Siren 60 sn susturuldu (alarm devam ediyor)\n");
    } else if (SIMULASYON_MODU) {
      Serial.println("\n[Buton] Sonraki senaryo");
      uint8_t sonraki = (static_cast<uint8_t>(Simulasyon::aktifSenaryo()) + 1)
                        % static_cast<uint8_t>(Senaryo::ADET);
      Simulasyon::senaryoSec(static_cast<Senaryo>(sonraki));
    }
  }

  static unsigned long sonOkuma = 0;
  if (millis() - sonOkuma >= SENSOR_OKUMA_MS) {
    sonOkuma = millis();

    if (SIMULASYON_MODU) {
      veri = Simulasyon::oku();
    }

    // Gercek NTC: simulasyonun baca sicakligini gercek olcumle degistir
    if (GERCEK_NTC) {
      float sicaklik;
      if (Sensorler::bacaSicakligiOku(sicaklik)) {
        veri.bacaC = sicaklik;
      } else {
        static unsigned long sonUyari = 0;
        if (millis() - sonUyari >= 10000) {   // 10 sn'de bir uyar, ekrani doldurma
          sonUyari = millis();
          Serial.println("[UYARI] NTC okunamiyor: baglantiyi kontrol edin");
        }
      }
    }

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

  Gosterge::guncelle(durum.seviye);  // her dongude cagrilir, beklemeden calisir
  Siren::guncelle(durum);
}