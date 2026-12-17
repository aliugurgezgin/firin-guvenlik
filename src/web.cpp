#include "web.h"
#include "config.h"
#include "secrets.h"
#include "web_sayfa.h"
#include "profiller.h"
#include "simulasyon.h"
#include "siren.h"
#include "roleler.h"
#include "gaz.h"
#include "enerji.h"
#include "bildirim.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

extern const Profil* aktifProfil;   // main.cpp'de tanimli

namespace {
  WebServer sunucu(80);
  Preferences ayarlar;              // kalici hafiza (NVS): profil secimi burada saklanir

  const SensorVerisi* pVeri   = nullptr;
  const AlarmDurumu*  pDurum  = nullptr;
  const Teshis*       pTeshis = nullptr;

  constexpr int PROFIL_ADET = sizeof(PROFILLER) / sizeof(PROFILLER[0]);

  // Ana sayfa
  void anaSayfa() {
    sunucu.send(200, "text/html; charset=utf-8", WEB_SAYFA);
  }

  // Sistemin anlik durumunu JSON olarak gonderir
  void durumApi() {
    static char json[800];
    // Metinler yerine sira numaralari (kod) gonderilir; Turkce karsiliklari sayfada.
    snprintf(json, sizeof(json),
      "{\"surum\":\"%s\",\"profil\":\"%s\",\"profilNo\":%d,\"senaryo\":%d,"
      "\"co\":%.1f,\"yanici\":%.1f,\"baca\":%.1f,\"egim\":%.1f,"
      "\"firin\":%d,\"seviye\":\"%s\",\"tur\":%d,\"teshis\":%d,"
      "\"fan\":%s,\"vana\":%s,\"siren\":%s,"
      "\"mq2\":%.0f,\"mq7\":%.0f,\"isiniyor\":%s,\"sure\":%lu,"
      "\"kapi\":%s,\"kapiModulu\":%s,\"su\":%s,\"suSensoru\":%s,"
      "\"sebeke\":%s,\"pilVar\":%s,\"pilV\":%.2f,\"pilYuzde\":%u,\"internet\":%s}",
      FIRMWARE_SURUM, aktifProfil->ad, static_cast<int>(aktifProfil->tur),
      static_cast<int>(Simulasyon::aktifSenaryo()),
      pVeri->coPpm, pVeri->yaniciLel, pVeri->bacaC, Firin::egim(),
      static_cast<int>(Firin::durum()),
      Alarm::seviyeAdi(pDurum->seviye), static_cast<int>(pDurum->tur),
      static_cast<int>(*pTeshis),
      Roleler::fanAcik()    ? "true" : "false",
      Roleler::vanaKapali() ? "true" : "false",
      Siren::caliyor()      ? "true" : "false",
      Gaz::mq2mV(), Gaz::mq7Hazir() ? Gaz::mq7mV() : -1.0f,
      Gaz::isiniyor()       ? "true" : "false",
      millis() / 1000,
      pVeri->kapiAcik             ? "true" : "false",
      aktifProfil->kapiModulu     ? "true" : "false",
      pVeri->suVar                ? "true" : "false",
      aktifProfil->suSensoru      ? "true" : "false",
      Enerji::sebekeVar()         ? "true" : "false",
      Enerji::pilOlculuyor()      ? "true" : "false",
      Enerji::pilVoltaj(), (unsigned)Enerji::pilYuzde(),
      Bildirim::bagli()           ? "true" : "false");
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

  // Profil secimi: aktif profili degistirir, kalici hafizaya yazar, bildirim gonderir
  void profilApi() {
    if (!sunucu.hasArg("no")) {
      sunucu.send(400, "text/plain", "hata");
      return;
    }
    int no = sunucu.arg("no").toInt();
    if (no < 0 || no >= PROFIL_ADET) {
      sunucu.send(400, "text/plain", "gecersiz profil");
      return;
    }
    if (no == static_cast<int>(aktifProfil->tur)) {
      sunucu.send(200, "text/plain", "ayni profil");
      return;
    }
    aktifProfil = &profilGetir(static_cast<ProfilTuru>(no));
    ayarlar.putUChar("profil", static_cast<uint8_t>(no));
    Serial.printf("\n[Web] Profil degistirildi: %s\n\n", aktifProfil->ad);

    char metin[128];
    snprintf(metin, sizeof(metin),
             "Yeni profil: %s\nAlarm eşikleri bu profile göre değişti.", aktifProfil->ad);
    Bildirim::gonder("Profil değiştirildi", metin, 3, "gear");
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

  // Kayitli profil varsa onu kullan (yoksa main.cpp'deki varsayilan kalir)
  ayarlar.begin("firin", false);
  int kayitli = ayarlar.getUChar("profil", 255);
  if (kayitli >= 0 && kayitli < PROFIL_ADET) {
    aktifProfil = &profilGetir(static_cast<ProfilTuru>(kayitli));
    Serial.printf("[Web] Kayitli profil yuklendi: %s\n", aktifProfil->ad);
  }

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_ADI, AP_SIFRE)) {
    Serial.println("[Web] HATA: Wi-Fi agi acilamadi! Sifre en az 8 karakter mi?");
  }
  Serial.printf("[Web] Wi-Fi agi: %s | Adres: http://%s\n",
                AP_ADI, WiFi.softAPIP().toString().c_str());

  sunucu.on("/", anaSayfa);
  sunucu.on("/api/durum", durumApi);
  sunucu.on("/api/sustur", susturApi);
  sunucu.on("/api/senaryo", senaryoApi);
  sunucu.on("/api/profil", profilApi);
  sunucu.onNotFound(bulunamadi);
  sunucu.begin();
}

void guncelle() {
  sunucu.handleClient();
}

} // namespace Web