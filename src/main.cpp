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
#include "roleler.h"
#include "ses.h"
#include "gaz.h"
#include "web.h"
#include "kapi_su.h"
#include "enerji.h"
#include "bildirim.h"
#include "rozet.h"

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
                d.tepki.fan             ? "ACIK"      : "kapali",
                Roleler::vanaKapali()   ? "KAPALI"    : "acik",
                d.tepki.siren     ? "CALIYOR"   : "sessiz");
  if (t != Teshis::YOK) {
    Serial.printf("*** TESHIS: %s ***\n", Firin::teshisMetni(t));
  }
  Serial.println();
}

// Gaz sensorlerinin ham degerlerini yazar (5 saniyede bir)
void gazYazdir() {
  if (Gaz::isiniyor()) {
    Serial.printf("[GAZ] ISINIYOR (%lu sn kaldi)\n", Gaz::isinmaKalanSn());
  }
  Serial.printf("[MQ-2] ADC: %4.0f mV | Rs: %6.1f kOhm\n",
                Gaz::mq2mV(), Gaz::mq2Rs() / 1000.0f);
  Serial.printf("[MQ-7] Faz: %s (%lu sn kaldi) | ",
                Gaz::mq7Faz(), Gaz::mq7FazKalanSn());
  if (Gaz::mq7Hazir()) {
    Serial.printf("Son olcum ADC: %4.0f mV | Rs: %6.1f kOhm\n",
                  Gaz::mq7mV(), Gaz::mq7Rs() / 1000.0f);
  } else {
    Serial.println("Ilk olcum bekleniyor");
  }
}

// Kapi ve su sensorlerinin durumu (5 saniyede bir)
void kapiSuYazdir() {
  Serial.printf("[KAPI] %s | [SU] %4u mV -> %s\n",
                KapiSu::kapiAcik() ? "ACIK  " : "KAPALI",
                (unsigned)KapiSu::suMv(),
                KapiSu::suVar() ? "VAR" : "YOK");
}

// Sebeke ve pil durumu (5 saniyede bir)
void enerjiYazdir() {
  Serial.printf("[ENERJI] Sebeke: %s (%.2f V) | ",
                Enerji::sebekeVar() ? "VAR " : "YOK - PILDE", Enerji::sebekeVoltaj());
  if (Enerji::pilOlculuyor()) {
    Serial.printf("Pil: %.2f V %%%u%s\n",
                  Enerji::pilVoltaj(), Enerji::pilYuzde(),
                  Enerji::pilZayif() ? " ZAYIF" : "");
  } else {
    Serial.printf("Pil: olculemiyor (%.2f V)\n", Enerji::pilVoltaj());
  }
}

// Elektrik kesilince/gelince ve pil zayiflayinca: Serial + telefona bildirim
void enerjiOlayiIsle() {
  char metin[128];
  switch (Enerji::olayAl()) {
    case Enerji::Olay::ELEKTRIK_KESILDI:
      Serial.println("\n[ENERJI] ELEKTRIK KESILDI - sistem pilde calisiyor\n");
      snprintf(metin, sizeof(metin), "Sistem pilde çalışmaya devam ediyor.\nPil: %%%u (%.2f V)",
               Enerji::pilYuzde(), Enerji::pilVoltaj());
      Bildirim::gonder("Elektrik kesildi", metin, 4, "electric_plug");
      break;
    case Enerji::Olay::ELEKTRIK_GELDI:
      Serial.println("\n[ENERJI] Elektrik geri geldi\n");
      snprintf(metin, sizeof(metin), "Sistem yeniden şebekeden çalışıyor, pil şarj oluyor.\nPil: %%%u",
               Enerji::pilYuzde());
      Bildirim::gonder("Elektrik geri geldi", metin, 3, "white_check_mark");
      break;
    case Enerji::Olay::PIL_ZAYIF:
      Serial.println("\n[ENERJI] PIL ZAYIF - elektrik hala yok\n");
      snprintf(metin, sizeof(metin), "Elektrik hâlâ yok. Pil: %%%u (%.2f V)\nSistem yakında kapanabilir.",
               Enerji::pilYuzde(), Enerji::pilVoltaj());
      Bildirim::gonder("Pil zayıf", metin, 5, "battery");
      break;
    default:
      break;
  }
}

enum class ButonOlayi { YOK, KISA, UZUN };

// Butonu okur: kisa basip birakmak = KISA, 3 sn basili tutmak = UZUN.
// Buton GPIO ile GND arasinda; basilinca pin LOW olur.
ButonOlayi butonOku() {
  static bool kararli = HIGH;          // titresimden arindirilmis durum
  static bool sonOkunan = HIGH;
  static unsigned long sonDegisim = 0;
  static unsigned long basmaAni = 0;
  static bool uzunBildirildi = false;

  bool okunan = digitalRead(PIN_BUTON);
  if (okunan != sonOkunan) {           // temas sicriyor olabilir, zamani baslat
    sonOkunan = okunan;
    sonDegisim = millis();
  }
  if (millis() - sonDegisim < BUTON_DEBOUNCE_MS) return ButonOlayi::YOK;

  if (okunan != kararli) {
    kararli = okunan;
    if (kararli == LOW) {              // yeni basildi
      basmaAni = millis();
      uzunBildirildi = false;
    } else if (!uzunBildirildi) {      // birakildi, uzun degildi
      return ButonOlayi::KISA;
    }
  }
  if (kararli == LOW && !uzunBildirildi && millis() - basmaAni >= BUTON_UZUN_BASMA_MS) {
    uzunBildirildi = true;             // basili tutarken bir kez UZUN
    return ButonOlayi::UZUN;
  }
  return ButonOlayi::YOK;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(PIN_BUTON, INPUT_PULLUP);
  Roleler::baslat();
  Gosterge::baslat();
  Siren::baslat();
  Ses::baslat();
  Sensorler::baslat();
  KapiSu::baslat();
  Enerji::baslat();
  Gaz::baslat();
  Web::baslat(&veri, &durum, &teshis);
  Bildirim::baslat();   // Web'den sonra: kendi agi acik kalir + hotspot'a baglanir
  Rozet::baslat();      // Wi-Fi acildiktan sonra: calisan rozetine yayin

  Serial.printf("\nFirin Guvenlik Sistemi v%s\n", FIRMWARE_SURUM);
  Serial.printf("Mod: %s | Profil: %s\n",
                SIMULASYON_MODU ? "SIMULASYON" : "GERCEK SENSOR", aktifProfil->ad);
  if (GERCEK_NTC) {
    Serial.println("Baca sicakligi: GERCEK NTC (diger degerler simulasyon)");
  }
  if (GERCEK_KAPI) Serial.println("Kapi: GERCEK sensor (GPIO27)");
  if (GERCEK_SU)   Serial.println("Su: GERCEK sensor (GPIO33, besleme GPIO26)");

  if (SIMULASYON_MODU) {
    Simulasyon::baslat();
    Simulasyon::menuYazdir();
  }
}

void loop() {
  if (SIMULASYON_MODU) {
    Simulasyon::komutKontrol();
  }

  // MQ-2 okumasi ve MQ-7 isitma dongusu (beklemeden calisir)
  Gaz::guncelle();

  // Kapi ve su sensorleri (beklemeden calisir)
  KapiSu::guncelle();

  // Pil seviyesi ve sebeke (saniyede bir olcer); olay varsa bildir
  Enerji::guncelle();
  enerjiOlayiIsle();

  // Telefondan gelen istekleri cevapla
  Web::guncelle();

  // Hotspot baglantisini izle (bildirimler ayri gorevde gonderilir)
  Bildirim::guncelle();

  // Buton:
  //   KISA: siren caliyorsa susturur; calmiyorsa (simulasyonda) sonraki senaryo
  //   UZUN (3 sn): kapali vanayi acar (gaz yoksa)
  ButonOlayi olay = butonOku();
  if (olay == ButonOlayi::KISA) {
    if (Siren::caliyor()) {
      Siren::sustur(durum.seviye);
      Serial.println("\n[Buton] Siren 60 sn susturuldu (alarm devam ediyor)\n");
    } else if (SIMULASYON_MODU) {
      Serial.println("\n[Buton] Sonraki senaryo");
      uint8_t sonraki = (static_cast<uint8_t>(Simulasyon::aktifSenaryo()) + 1)
                        % static_cast<uint8_t>(Senaryo::ADET);
      Simulasyon::senaryoSec(static_cast<Senaryo>(sonraki));
    }
  } else if (olay == ButonOlayi::UZUN) {
    if (!Roleler::vanaKapali()) {
      Serial.println("\n[Buton] Vana zaten acik\n");
    } else if (Roleler::vanaAc(durum.tepki.vanaKapat)) {
      Serial.println("\n[Buton] Vana elle ACILDI\n");
    } else {
      Serial.println("\n[Buton] Gaz hala var, vana ACILMADI\n");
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

    // Gercek kapi ve su sensorleri: simulasyonun degerlerini degistir
    if (GERCEK_KAPI) veri.kapiAcik = KapiSu::kapiAcik();
    if (GERCEK_SU)   veri.suVar    = KapiSu::suVar();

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
    Roleler::guncelle(yeni.tepki);   // fan ve vana rolelerini ayarla

    if (yeni.seviye != durum.seviye || yeni.tur != durum.tur || yeniTeshis != teshis) {
      alarmYazdir(yeni, yeniTeshis);
    }
    // Alarm bitti ama vana kilitli kaldiysa kullaniciya bir kez hatirlat
    if (yeni.seviye == AlarmSeviyesi::NORMAL && durum.seviye != AlarmSeviyesi::NORMAL
        && Roleler::vanaKapali()) {
      Serial.println("[Vana] Alarm bitti ama vana KAPALI kaldi. Acmak icin butona 3 sn basin.\n");
    }

    // Telefona bildirim (gerekirse; beklemeden kuyruga ekler)
    Bildirim::alarmKontrol(yeni, veri, aktifProfil->ad,
                           yeniTeshis != Teshis::YOK ? Firin::teshisMetni(yeniTeshis) : nullptr);

    durum  = yeni;
    teshis = yeniTeshis;
    veriYazdir(veri, durum);
  }

  // Gaz, kapi ve su sensorlerinin durumu: 5 saniyede bir
  static unsigned long sonGazYazdirma = 0;
  if (millis() - sonGazYazdirma >= 5000) {
    sonGazYazdirma = millis();
    gazYazdir();
    kapiSuYazdir();
    enerjiYazdir();
  }

  Rozet::guncelle(durum.seviye);     // rozete alarm seviyesini yayinla
  Gosterge::guncelle(durum.seviye);  // her dongude cagrilir, beklemeden calisir
  Siren::guncelle(durum);
  Ses::guncelle(durum.seviye, Siren::caliyor());
}
