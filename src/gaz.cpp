#include "gaz.h"
#include "config.h"

namespace {
  enum class Faz { YUKSEK, DUSUK };

  unsigned long acilisZamani = 0;
  unsigned long sonMq2Okuma  = 0;
  float m2mV = 0;

  Faz           faz          = Faz::YUKSEK;
  unsigned long fazBaslangic = 0;
  float m7mV    = 0;
  bool  m7Hazir = false;

  float ortalamaMv(uint8_t pin) {
    uint32_t toplam = 0;
    for (uint8_t i = 0; i < MQ_ORNEK; i++) {
      toplam += analogReadMilliVolts(pin);
    }
    return toplam / (float)MQ_ORNEK;
  }

  // ADC geriliminden sensor direncini (Rs) hesaplar.
  // Sensor cikisi (yuk direnci uzerindeki gerilim) = ADC * 1.5
  // Rs = Ryuk * (Vcc - Vcikis) / Vcikis
  float rsHesapla(float adcMv) {
    float vCikis = adcMv * MQ_BOLUCU_CARPAN;
    if (vCikis < 10) vCikis = 10;                          // sifira bolmeyi onle
    if (vCikis > MQ_VCC_MV - 10) vCikis = MQ_VCC_MV - 10;
    return MQ_YUK_DIRENCI * (MQ_VCC_MV - vCikis) / vCikis;
  }

  // MQ-7 isiticisi: 255 = tam 5 V, MQ7_DUSUK_PWM = ~1.4 V etkin
  void isitici(uint8_t doluluk) {
    analogWrite(PIN_MQ7_ISITICI, doluluk);
  }

  unsigned long fazSuresi() {
    return faz == Faz::YUKSEK ? MQ7_YUKSEK_MS : MQ7_DUSUK_MS;
  }
}

namespace Gaz {

void baslat() {
  acilisZamani = millis();
  faz          = Faz::YUKSEK;
  fazBaslangic = millis();
  isitici(255);
}

void guncelle() {
  unsigned long simdi = millis();

  // MQ-2: yarim saniyede bir oku
  if (simdi - sonMq2Okuma >= 500) {
    sonMq2Okuma = simdi;
    m2mV = ortalamaMv(PIN_MQ2);
  }

  // MQ-7 isitma dongusu
  if (simdi - fazBaslangic >= fazSuresi()) {
    if (faz == Faz::YUKSEK) {
      faz = Faz::DUSUK;
      isitici(MQ7_DUSUK_PWM);
    } else {
      m7mV    = ortalamaMv(PIN_MQ7);   // DUSUK fazin sonunda olc
      m7Hazir = true;
      faz = Faz::YUKSEK;
      isitici(255);
    }
    fazBaslangic = simdi;
  }
}

bool isiniyor() { return millis() - acilisZamani < MQ_ISINMA_MS; }

unsigned long isinmaKalanSn() {
  unsigned long gecen = millis() - acilisZamani;
  return gecen >= MQ_ISINMA_MS ? 0 : (MQ_ISINMA_MS - gecen) / 1000;
}

float mq2mV() { return m2mV; }
float mq2Rs() { return rsHesapla(m2mV); }

bool  mq7Hazir() { return m7Hazir; }
float mq7mV()    { return m7mV; }
float mq7Rs()    { return rsHesapla(m7mV); }

const char* mq7Faz() { return faz == Faz::YUKSEK ? "YUKSEK" : "DUSUK"; }

unsigned long mq7FazKalanSn() {
  unsigned long gecen = millis() - fazBaslangic;
  unsigned long sure  = fazSuresi();
  return gecen >= sure ? 0 : (sure - gecen) / 1000;
}

} // namespace Gaz