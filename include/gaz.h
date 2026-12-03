#pragma once
#include <Arduino.h>

// MQ-2 (yanici gaz / duman) ve MQ-7 (karbonmonoksit) sensorleri.
//
// MQ-2: isiticisi surekli 5 V; her an okunabilir.
// MQ-7: isiticisi dongusel calisir (uretici verisine gore):
//   60 sn YUKSEK (5 V)  : sensor temizlenir, bu fazda olcum yapilmaz
//   90 sn DUSUK (~1.4 V): CO olculur; olcum fazin SONUNDA alinir
// Yani MQ-7 degeri 2.5 dakikada bir guncellenir.
//
// Rs: sensorun direnci. Ortamda gaz arttikca Rs DUSER.
namespace Gaz {
  void baslat();
  void guncelle();                 // her dongude cagrilir, beklemeden calisir

  bool isiniyor();                 // acilistaki 3 dakikalik isinma suruyor mu
  unsigned long isinmaKalanSn();

  float mq2mV();                   // ADC'nin gordugu gerilim (mV)
  float mq2Rs();                   // sensor direnci (ohm)

  bool  mq7Hazir();                // en az bir olcum tamamlandi mi
  float mq7mV();                   // son tamamlanan olcum (mV)
  float mq7Rs();                   // ohm
  const char* mq7Faz();            // "YUKSEK" / "DUSUK"
  unsigned long mq7FazKalanSn();
}