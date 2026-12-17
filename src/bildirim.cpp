#include "bildirim.h"
#include "config.h"
#include "secrets.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#if !defined(WIFI_ADI) || !defined(WIFI_SIFRE) || !defined(NTFY_KONU)
#error "secrets.h icine WIFI_ADI, WIFI_SIFRE ve NTFY_KONU eklenmeli"
#endif

namespace Bildirim {

namespace {
  struct Mesaj {
    char baslik[96];
    char metin[320];
    char etiket[32];
    uint8_t oncelik;
  };

  QueueHandle_t kuyruk = nullptr;
  bool sonBagli = false;
  unsigned long sonKontrol = 0;

  // Alarm bildirimi durumu
  AlarmSeviyesi sonSeviye = AlarmSeviyesi::NORMAL;
  TehlikeTuru   sonTur    = TehlikeTuru::YOK;
  unsigned long sonGonderim = 0;

  // JSON icin metni kacisli kopyalar (" \ ve satir sonu)
  size_t jsonEkle(char* hedef, size_t boyut, const char* kaynak) {
    size_t n = 0;
    for (const char* p = kaynak; *p && n + 2 < boyut; p++) {
      if (*p == '"' || *p == '\\') { hedef[n++] = '\\'; hedef[n++] = *p; }
      else if (*p == '\n')         { hedef[n++] = '\\'; hedef[n++] = 'n'; }
      else                         { hedef[n++] = *p; }
    }
    hedef[n] = '\0';
    return n;
  }

  bool httpGonder(const Mesaj& m) {
    char b[192], t[640], e[64];
    jsonEkle(b, sizeof(b), m.baslik);
    jsonEkle(t, sizeof(t), m.metin);
    jsonEkle(e, sizeof(e), m.etiket);

    char json[1024];
    snprintf(json, sizeof(json),
             "{\"topic\":\"%s\",\"title\":\"%s\",\"message\":\"%s\",\"priority\":%u,\"tags\":[\"%s\"]}",
             NTFY_KONU, b, t, m.oncelik, e);

    WiFiClientSecure istemci;
    istemci.setInsecure();               // prototip: sertifika dogrulanmiyor
    HTTPClient http;
    http.setTimeout(8000);
    if (!http.begin(istemci, "https://ntfy.sh/")) return false;
    http.addHeader("Content-Type", "application/json");
    int kod = http.POST(json);
    http.end();
    Serial.printf("[Bildirim] Gonderildi: \"%s\" -> HTTP %d\n", m.baslik, kod);
    return kod == 200;
  }

  // Ayri gorev: kuyruktan mesaj alir, internet varsa gonderir
  void gonderimGorevi(void*) {
    Mesaj m;
    for (;;) {
      if (xQueueReceive(kuyruk, &m, portMAX_DELAY) != pdTRUE) continue;

      // Baglanti yoksa 30 sn'ye kadar bekle
      for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) vTaskDelay(pdMS_TO_TICKS(1000));
      if (WiFi.status() != WL_CONNECTED) {
        Serial.printf("[Bildirim] Internet yok, gonderilemedi: \"%s\"\n", m.baslik);
        continue;
      }
      for (int deneme = 0; deneme < 3; deneme++) {
        if (httpGonder(m)) break;
        vTaskDelay(pdMS_TO_TICKS(3000));
      }
    }
  }

  const char* seviyeTr(AlarmSeviyesi s) {
    switch (s) {
      case AlarmSeviyesi::DIKKAT:  return "Dikkat";
      case AlarmSeviyesi::TEHLIKE: return "Tehlike";
      case AlarmSeviyesi::ACIL:    return "ACİL";
      default:                     return "Normal";
    }
  }

  const char* turTr(TehlikeTuru t) {
    switch (t) {
      case TehlikeTuru::KARBONMONOKSIT: return "Karbonmonoksit (CO) algılandı";
      case TehlikeTuru::YANICI_GAZ:     return "Yanıcı gaz kaçağı";
      case TehlikeTuru::DUMAN_YANGIN:   return "Duman / yangın şüphesi";
      case TehlikeTuru::ASIRI_SICAKLIK: return "Baca aşırı sıcak";
      case TehlikeTuru::SU_SIZINTISI:   return "Su sızıntısı";
      default:                          return "Bilinmeyen tehlike";
    }
  }

  uint8_t oncelik(AlarmSeviyesi s) {
    switch (s) {
      case AlarmSeviyesi::DIKKAT:  return 3;
      case AlarmSeviyesi::TEHLIKE: return 4;
      case AlarmSeviyesi::ACIL:    return 5;
      default:                     return 2;
    }
  }

  const char* etiket(AlarmSeviyesi s) {
    switch (s) {
      case AlarmSeviyesi::DIKKAT:  return "warning";
      case AlarmSeviyesi::TEHLIKE: return "rotating_light";
      case AlarmSeviyesi::ACIL:    return "fire";
      default:                     return "white_check_mark";
    }
  }
}

void baslat() {
  if (!BILDIRIM_AKTIF) return;
  kuyruk = xQueueCreate(6, sizeof(Mesaj));
  xTaskCreatePinnedToCore(gonderimGorevi, "bildirim", 10240, nullptr, 1, nullptr, 0);

  WiFi.mode(WIFI_AP_STA);                // kendi agi (AP) acik kalir + hotspot'a baglan
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  Serial.printf("[Wi-Fi] Hotspot'a baglaniliyor: %s\n", WIFI_ADI);
}

void guncelle() {
  if (!BILDIRIM_AKTIF) return;
  if (millis() - sonKontrol < 1000) return;
  sonKontrol = millis();

  bool simdi = (WiFi.status() == WL_CONNECTED);
  if (simdi != sonBagli) {
    sonBagli = simdi;
    if (simdi) {
      Serial.printf("[Wi-Fi] Hotspot'a BAGLANDI, IP: %s\n", WiFi.localIP().toString().c_str());
      static bool ilkMesaj = true;
      if (ilkMesaj) {
        ilkMesaj = false;
        gonder("Fırın Güvenlik Sistemi çalışıyor",
               "Sistem açıldı ve internete bağlandı. Bildirimler aktif.", 2, "white_check_mark");
      }
    } else {
      Serial.println("[Wi-Fi] Hotspot baglantisi YOK (yeniden deneniyor)");
    }
  }
}

bool bagli() { return sonBagli; }

bool gonder(const char* baslik, const char* metin, uint8_t onc, const char* etk) {
  if (!BILDIRIM_AKTIF || kuyruk == nullptr) return false;
  Mesaj m;
  strncpy(m.baslik, baslik, sizeof(m.baslik) - 1); m.baslik[sizeof(m.baslik) - 1] = '\0';
  strncpy(m.metin,  metin,  sizeof(m.metin)  - 1); m.metin[sizeof(m.metin) - 1]   = '\0';
  strncpy(m.etiket, etk,    sizeof(m.etiket) - 1); m.etiket[sizeof(m.etiket) - 1] = '\0';
  m.oncelik = onc;
  if (xQueueSend(kuyruk, &m, 0) != pdTRUE) {
    Serial.println("[Bildirim] Kuyruk dolu, mesaj atlandi");
    return false;
  }
  return true;
}

void alarmKontrol(const AlarmDurumu& yeni, const SensorVerisi& v,
                  const char* profilAdi, const char* teshisMetni) {
  if (!BILDIRIM_AKTIF) return;
  unsigned long simdi = millis();
  int eskiS = static_cast<int>(sonSeviye);
  int yeniS = static_cast<int>(yeni.seviye);

  bool yukseldi    = yeniS > eskiS;
  bool turDegisti  = yeniS == eskiS && yeniS > 0 && yeni.tur != sonTur;
  bool normaleDondu = yeniS == 0 && eskiS > 0;
  bool dustu       = yeniS < eskiS && yeniS > 0 && simdi - sonGonderim >= BILDIRIM_DUSUS_MS;
  bool hatirlat    = yeniS >= static_cast<int>(AlarmSeviyesi::TEHLIKE) && yeniS == eskiS
                     && simdi - sonGonderim >= BILDIRIM_HATIRLATMA_MS;

  if (!(yukseldi || turDegisti || normaleDondu || dustu || hatirlat)) return;

  char baslik[96], metin[320];
  if (normaleDondu) {
    snprintf(baslik, sizeof(baslik), "Durum normale döndü");
    snprintf(metin, sizeof(metin),
             "Alarm sona erdi.\nCO: %.0f ppm | Yanıcı: %.0f %%LEL | Baca: %.0f °C\nProfil: %s",
             v.coPpm, v.yaniciLel, v.bacaC, profilAdi);
  } else {
    snprintf(baslik, sizeof(baslik), "%s%s: %s",
             hatirlat ? "(Sürüyor) " : "", seviyeTr(yeni.seviye), turTr(yeni.tur));
    int n = snprintf(metin, sizeof(metin),
             "CO: %.0f ppm | Yanıcı: %.0f %%LEL | Baca: %.0f °C\nProfil: %s",
             v.coPpm, v.yaniciLel, v.bacaC, profilAdi);
    if (n > 0 && n < (int)sizeof(metin)) {
      n += snprintf(metin + n, sizeof(metin) - n, "\nTepki: Fan %s, vana %s, siren %s",
                    yeni.tepki.fan ? "açık" : "kapalı",
                    yeni.tepki.vanaKapat ? "KAPATILDI" : "açık",
                    yeni.tepki.siren ? "çalıyor" : "sessiz");
    }
    if (teshisMetni && n > 0 && n < (int)sizeof(metin)) {
      snprintf(metin + n, sizeof(metin) - n, "\nTeşhis: %s", teshisMetni);
    }
  }

  if (gonder(baslik, metin, oncelik(yeni.seviye), etiket(yeni.seviye))) {
    sonGonderim = simdi;
  }
  sonSeviye = yeni.seviye;
  sonTur    = yeni.tur;
}

}