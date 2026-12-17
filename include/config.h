#pragma once
#include <Arduino.h>

// ================= Surum =================
#define FIRMWARE_SURUM "0.17"

// ================= Calisma modu =================
// true: sensorler yerine sahte veri kullanilir (parcalar gelene kadar)
constexpr bool SIMULASYON_MODU = true;
// true: simulasyon acikken bile baca sicakligi GERCEK NTC'den okunur
constexpr bool GERCEK_NTC = true;

// ================= Analog girisler =================
// Sadece ADC1 pinleri (32-39) kullaniyoruz: Wi-Fi acikken ADC2 calismaz.
constexpr uint8_t PIN_MQ7      = 34;
constexpr uint8_t PIN_MQ2      = 35;
constexpr uint8_t PIN_NTC      = 32;
constexpr uint8_t PIN_SU       = 33;
constexpr uint8_t PIN_PIL      = 36; // VP - 2. siparis
constexpr uint8_t PIN_PELTIER  = 39; // VN - 2. siparis

// ================= Dijital girisler =================
constexpr uint8_t PIN_BUTON    = 4;
constexpr uint8_t PIN_KAPI     = 27; // 2. siparis (manyetik kapi sensoru)

// ================= Cikislar =================
constexpr uint8_t PIN_MQ7_ISITICI = 18; // BC337 uzerinden PWM
constexpr uint8_t PIN_BUZZER      = 19; // BC337 uzerinden
constexpr uint8_t PIN_ROLE_FAN    = 16; // role 0V ile tetiklenir
constexpr uint8_t PIN_ROLE_VANA   = 17;
constexpr uint8_t PIN_LED_YESIL   = 21;
constexpr uint8_t PIN_LED_SARI    = 22;
constexpr uint8_t PIN_LED_KIRMIZI = 23;
constexpr uint8_t PIN_SES_DAC     = 25; // PAM8403 girisi
constexpr uint8_t PIN_DAHILI_LED  = 2;  // kartin uzerindeki mavi LED

// ================= Zamanlama =================
constexpr uint32_t SENSOR_OKUMA_MS = 1000;   // her saniye olc
constexpr uint32_t MQ7_YUKSEK_MS   = 60000;  // 60 sn 5V isitma
constexpr uint32_t MQ7_DUSUK_MS    = 90000;  // 90 sn 1.4V olcum

// ================= Alarm =================
// Alarm seviyesi dusmek icin deger, esigin %90'inin altina inmeli.
// Boylece esik civarinda dalgalanan deger alarmi surekli acip kapatmaz.
constexpr float HISTEREZIS = 0.90f;

// ================= Firin durum makinesi =================
constexpr float   FIRIN_CALISIYOR_C = 50;   // baca bunun ustundeyse firin yaniyor
constexpr float   EGIM_YUKSELIS     = 5;    // C/dk ustu: isiniyor
constexpr float   EGIM_DUSUS        = -5;   // C/dk alti: soguyor
constexpr float   EGIM_SABIT        = 3;    // |egim| bunun altindaysa sicaklik sabit
constexpr uint8_t EGIM_PENCERE_SN   = 30;   // egim son 30 saniyeye bakilarak hesaplanir

// ================= Buton =================
constexpr uint32_t BUTON_DEBOUNCE_MS = 50;  // temas sicramasini yok saymak icin

// ================= Siren (buzzer) =================
constexpr uint32_t SIREN_SUSTURMA_MS = 60000;  // butonla susturulunca 60 sn sessiz

// ================= NTC (baca sicakligi) =================
// Devre: 3V3 -> seri direnc -> (GPIO32) -> NTC -> GND
constexpr float NTC_SERI_DIRENC = 10000.0f;   // 10K (gercek bacada 4.7K daha uygun)
constexpr float NTC_R25         = 100000.0f;  // 25 C'deki direnci: 100K
constexpr float NTC_BETA        = 3950.0f;    // B degeri
constexpr float NTC_VCC_MV      = 3300.0f;    // besleme: 3.3 V
constexpr uint8_t NTC_ORNEK     = 16;         // gurultuye karsi 16 olcumun ortalamasi

// ================= Roleler (fan ve vana) =================
// Role karti 0 V (LOW) ile tetiklenir: LOW = role cekili, HIGH = birakik
constexpr uint8_t  ROLE_CEKILI = LOW;
constexpr uint8_t  ROLE_BIRAKIK = HIGH;
// Kapanan vana ancak butona bu kadar uzun basilinca (ve gaz yoksa) acilir
constexpr uint32_t BUTON_UZUN_BASMA_MS = 3000;

// ================= MQ gaz sensorleri =================
// Devre: 5V -> sensor (A..B) -> 10K -> (ADC) -> 20K -> GND
// Toplam yuk direnci 30K. ADC, sensor cikisinin 2/3'unu gorur (en fazla ~3.3 V).
constexpr float    MQ_YUK_DIRENCI   = 30000.0f;  // 10K + 20K
constexpr float    MQ_BOLUCU_CARPAN = 1.5f;      // ADC mV x 1.5 = sensor cikisi
constexpr float    MQ_VCC_MV        = 5000.0f;
constexpr uint8_t  MQ7_DUSUK_PWM    = 20;        // 255'te 20 = ~1.4 V etkin isitma
constexpr uint32_t MQ_ISINMA_MS     = 180000;    // acilista 3 dk isinma
constexpr uint8_t  MQ_ORNEK         = 16;        // 16 olcumun ortalamasi

// ---- Kapi ve su sensorleri ----
constexpr bool GERCEK_KAPI = true;          // false: kapi simulasyondan gelir
constexpr bool GERCEK_SU   = true;          // false: su simulasyondan gelir
constexpr uint8_t  PIN_SU_BESLEME = 26;     // su sensorunun + ucu (sadece olcerken acilir)
constexpr uint8_t  KAPI_KAPALI_SEVIYE = LOW;// NO reed + INPUT_PULLUP: miknatis yakin = LOW
constexpr uint32_t KAPI_DEBOUNCE_MS = 200;
constexpr uint32_t SU_OKUMA_MS  = 1000;     // su sensoru saniyede bir olculur
constexpr uint32_t SU_OTURMA_MS = 20;       // besleme acildiktan sonra bekleme
constexpr uint8_t  SU_ORNEK     = 8;
constexpr uint16_t SU_ESIK_MV   = 400;      // bunun ustu: su var
constexpr uint16_t SU_BIRAK_MV  = 200;      // bunun alti: su yok (histerezis)

// ---- Pil seviyesi (18650, 10k/10k bolucu -> GPIO36) ----
constexpr float    PIL_BOLUCU_CARPAN = 2.0f;   // 10k + 10k: pil = olculen x 2
constexpr uint8_t  PIL_ORNEK         = 16;
constexpr uint32_t PIL_OKUMA_MS      = 1000;
constexpr float    PIL_FILTRE        = 0.2f;   // 0..1, kucuk = daha yumusak
constexpr float    PIL_YOK_V         = 2.5f;   // altinda: pil/olcum kablosu yok
constexpr uint8_t  PIL_ZAYIF_YUZDE   = 20;

// ---- Bildirim (ntfy) ----
constexpr bool     BILDIRIM_AKTIF         = true;
constexpr uint32_t BILDIRIM_HATIRLATMA_MS = 300000; // Tehlike/Acil surerse 5 dk'da bir hatirlat
constexpr uint32_t BILDIRIM_DUSUS_MS      = 15000;  // seviye dususlerinde en az bekleme
constexpr uint32_t WIFI_DURUM_MS          = 10000;  // baglanti durumunu kontrol araligi

// ---- Sebeke (elektrik var mi) algilama: TP4056 "+" -> 10k/10k -> GPIO39 ----
constexpr uint8_t  PIN_SEBEKE      = 39;
constexpr float    SEBEKE_VAR_V    = 1.6f;   // bolucu ciktisi bunun ustu: elektrik var (5V -> ~2,5V)
constexpr float    SEBEKE_YOK_V    = 1.0f;   // bunun alti: elektrik yok (histerezis)
constexpr uint32_t SEBEKE_ONAY_MS  = 2000;   // degisiklik bu kadar surerse kabul et