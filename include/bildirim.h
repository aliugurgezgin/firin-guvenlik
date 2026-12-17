#pragma once
#include <Arduino.h>
#include "alarm.h"
#include "sensor_verisi.h"

// Telefona bildirim (ntfy.sh). ESP32 telefonun hotspot'una baglanir;
// kendi Wi-Fi agi (192.168.4.1) da acik kalir.
// Gonderim ayri bir FreeRTOS gorevinde yapilir, loop() hic beklemez.
namespace Bildirim {
  void baslat();     // Web::baslat()'tan SONRA cagrilir
  void guncelle();   // loop'ta: baglanti durumunu izler (bloklamaz)
  bool bagli();      // hotspot'a bagli mi

  // Kuyruga mesaj ekler (beklemez). Oncelik: 1 (en dusuk) - 5 (acil)
  bool gonder(const char* baslik, const char* metin, uint8_t oncelik, const char* etiket);

  // Alarm degisince/surunce gerekli bildirimi kendisi karar verip gonderir
  void alarmKontrol(const AlarmDurumu& yeni, const SensorVerisi& v,
                    const char* profilAdi, const char* teshisMetni);
}