#include "web.h"
#include "config.h"
#include "secrets.h"
#include "web_sayfa.h"
#include "profiller.h"
#include "simulasyon.h"
#include "siren.h"
#include "roleler.h"
#include "gaz.h"
#include <WiFi.h>
#include <WebServer.h>

extern const Profil* aktifProfil;   // main.cpp'de tanimli

namespace {
  WebServer sunucu(80);

  const SensorVerisi* pVeri   = nullptr;
  const AlarmDurumu*  pDurum  = nullptr;
  const Teshis*       pTeshis = nullptr;

  // Ana sayfa
  void anaSayfa() {
    sunucu.send(200, "text/html; charset=utf-8", WEB_SAYFA);
  }

  // Sistemin anlik durumunu JSON olarak gonderir
  void durumApi() {
    static char json[400];
    // Metinler yerine sira numaralari (kod) gonderilir; Turkce karsiliklari sayfada.
    snprintf(json, sizeof(json),
      "{\"surum\":\"%s\",\"profil\":\"%s\",\"senaryo\":%d,"
      "\"co\":%.1f,\"yanici\":%.1f,\"baca\":%.1f,\"egim\":%.1f,"
      "\"firin\":%d,\"seviye\":\"%s\",\"tur\":%d,\"teshis\":%d,"
      "\"fan\":%s,\"vana\":%s,\"siren\":%s,"
      "\"mq2\":%.0f,\"mq7\":%.0f,\"isiniyor\":%s,\"sure\":%lu}",
      FIRMWARE_SURUM, aktifProfil->ad, static_cast<int>(Simulasyon::aktifSenaryo()),
      pVeri->coPpm, pVeri->yaniciLel, pVeri->bacaC, Firin::egim(),
      static_cast<int>(Firin::durum()),
      Alarm::seviyeAdi(pDurum->seviye), static_cast<int>(pDurum->tur),
      static_cast<int>(*pTeshis),
      Roleler::fanAcik()    ? "true" : "false",
      Roleler::vanaKapali() ? "true" : "false",
      Siren::caliyor()      ? "true" : "false",
      Gaz::mq2mV(), Gaz::mq7Hazir() ? Gaz::mq7mV() : -1.0f,
      Gaz::isiniyor()       ? "true" : "false",
      millis() / 1000);
    sunucu.send(200, "application/json", json);
  }

  // Siren susturma (telefondan)
  void susturApi() {
    if (Siren::caliyor()) {
      Siren::sustur(pDurum->seviye);
      Serial.println("\n[Web] Siren 60 sn susturuldu\n");
    }
    sunucu.send(200, "text/plain", "ok");
  }

  // Test modu: senaryo secimi
  void senaryoApi() {
    if (!SIMULASYON_MODU || !sunucu.hasArg("no")) {
      sunucu.send(400, "text/plain", "hata");
      return;
    }
    int no = sunucu.arg("no").toInt();
    if (no < 0 || no >= static_cast<int>(Senaryo::ADET)) {
      sunucu.send(400, "text/plain", "gecersiz senaryo");
      return;
    }
    Serial.println("\n[Web] Senaryo degistirildi");
    Simulasyon::senaryoSec(static_cast<Senaryo>(no));
    sunucu.send(200, "text/plain", "ok");
  }

  void bulunamadi() {
    sunucu.send(404, "text/plain", "Sayfa bulunamadi");
  }
}

namespace Web {

void baslat(const SensorVerisi* veri, const AlarmDurumu* durum, const Teshis* teshis) {
  pVeri   = veri;
  pDurum  = durum;
  pTeshis = teshis;

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_ADI, AP_SIFRE)) {
    Serial.println("[Web] HATA: Wi-Fi agi acilamadi! Sifre en az 8 karakter mi?");
  }  Serial.printf("[Web] Wi-Fi agi: %s | Adres: http://%s\n",
                AP_ADI, WiFi.softAPIP().toString().c_str());

  sunucu.on("/", anaSayfa);
  sunucu.on("/api/durum", durumApi);
  sunucu.on("/api/sustur", susturApi);
  sunucu.on("/api/senaryo", senaryoApi);
  sunucu.onNotFound(bulunamadi);
  sunucu.begin();
}

void guncelle() {
  sunucu.handleClient();
}

} // namespace Web
