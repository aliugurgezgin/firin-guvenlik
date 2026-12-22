#include "rozet.h"
#include "rozet_paket.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

namespace Rozet {

namespace {
  const unsigned long YAYIN_MS = 250;     // saniyede 4 paket: biri kaybolsa da digeri ulasir
  const uint8_t HERKES[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

  bool hazir = false;
  uint32_t sayac = 0;
  uint8_t sonSeviye = 0;
  unsigned long sonYayin = 0;
}

void baslat() {
  if (esp_now_init() != ESP_OK) {
    Serial.println("[Rozet] HATA: ESP-NOW baslatilamadi");
    return;
  }
  esp_now_peer_info_t es = {};
  memcpy(es.peer_addr, HERKES, 6);
  es.channel = 0;                         // 0: Wi-Fi hangi kanaldaysa o
  es.ifidx   = WIFI_IF_AP;                // cihazin kendi agi hep acik
  es.encrypt = false;                     // yayin paketleri sifrelenemez
  if (esp_now_add_peer(&es) != ESP_OK) {
    Serial.println("[Rozet] HATA: yayin adresi eklenemedi");
    return;
  }
  hazir = true;
  Serial.printf("[Rozet] Yayin basladi (Wi-Fi kanali %d)\n", (int)WiFi.channel());
}

void guncelle(AlarmSeviyesi seviye) {
  if (!hazir) return;
  uint8_t s = static_cast<uint8_t>(seviye);
  // Seviye degistiyse hemen, degismediyse YAYIN_MS'de bir gonder
  if (s == sonSeviye && millis() - sonYayin < YAYIN_MS) return;
  sonSeviye = s;
  sonYayin = millis();

  RozetPaket p;
  p.imza   = ROZET_IMZA;
  p.seviye = s;
  p.sayac  = ++sayac;
  esp_now_send(HERKES, reinterpret_cast<const uint8_t*>(&p), sizeof(p));
}

}