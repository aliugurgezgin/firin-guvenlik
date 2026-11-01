#include <Arduino.h>
#include "config.h"
#include "profiller.h"
#include "sensor_verisi.h"
#include "simulasyon.h"

const Profil* aktifProfil = &profilGetir(VARSAYILAN_PROFIL);
SensorVerisi veri;

void veriYazdir(const SensorVerisi& v) {
  Serial.printf("CO: %6.1f ppm | Yanici: %5.1f %%LEL | Baca: %5.1f C | Su: %s | Kapi: %s\n",
                v.coPpm, v.yaniciLel, v.bacaC,
                v.suVar ? "VAR" : "yok",
                v.kapiAcik ? "ACIK" : "kapali");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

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

    veriYazdir(veri);
  }
}