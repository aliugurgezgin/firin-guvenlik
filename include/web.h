#pragma once
#include <Arduino.h>
#include "sensor_verisi.h"
#include "alarm.h"
#include "firin.h"

// ESP32 kendi Wi-Fi agini kurar (Access Point) ve icinde bir web sitesi calistirir.
// Telefon bu aga baglanip tarayicida 192.168.4.1 adresini acar.
// Internet gerekmez: yurtta, okulda, sahada ayni sekilde calisir.
namespace Web {
  // Sistemin anlik durumunu gosteren degiskenlerin adreslerini alir
  void baslat(const SensorVerisi* veri, const AlarmDurumu* durum, const Teshis* teshis);
  void guncelle();   // her dongude cagrilir: gelen istekleri cevaplar
}