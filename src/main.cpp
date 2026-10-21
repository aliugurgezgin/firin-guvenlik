#include <Arduino.h>
#include "config.h"
#include "profiller.h"

const Profil* aktifProfil = &profilGetir(VARSAYILAN_PROFIL);

void esikYazdir(const char* ad, const EsikDegerleri& e, const char* birim) {
  Serial.printf("  %-7s dikkat: %.0f | tehlike: %.0f | acil: %.0f %s\n",
                ad, e.dikkat, e.tehlike, e.acil, birim);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.printf("\nFirin Guvenlik Sistemi v%s\n", FIRMWARE_SURUM);
  Serial.printf("Mod: %s\n", SIMULASYON_MODU ? "SIMULASYON" : "GERCEK SENSOR");
  Serial.printf("Aktif profil: %s\n", aktifProfil->ad);
  esikYazdir("CO", aktifProfil->co, "ppm");
  esikYazdir("Yanici", aktifProfil->yanici, "%LEL");
  esikYazdir("Baca", aktifProfil->baca, "C");
  Serial.printf("  Kapi modulu: %s | Su sensoru: %s\n",
                aktifProfil->kapiModulu ? "acik" : "kapali",
                aktifProfil->suSensoru ? "acik" : "kapali");
}

void loop() {
}