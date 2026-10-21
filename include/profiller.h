#pragma once
#include <Arduino.h>

// Sistemin calisabilecegi 3 ortam
enum class ProfilTuru : uint8_t { FABRIKA, KUCUK_ISLETME, KAZAN_DAIRESI };

// Her olcum icin 3 esik: bunlar asilinca 1., 2. ve 3. alarm seviyesi baslar
struct EsikDegerleri {
  float dikkat;
  float tehlike;
  float acil;
};

struct Profil {
  ProfilTuru tur;
  const char* ad;
  EsikDegerleri co;      // karbonmonoksit, ppm
  EsikDegerleri yanici;  // yanici gaz, % patlama alt siniri (LEL)
  EsikDegerleri baca;    // baca sicakligi, derece C
  bool kapiModulu;       // giris guvenlik isigi kullanilsin mi
  bool suSensoru;        // su sizintisi izlensin mi
};

// Baslangic degerleri: testlerde ayarlanacak.
// Sira, ProfilTuru'ndaki sirayla AYNI olmali.
constexpr Profil PROFILLER[] = {
  { ProfilTuru::FABRIKA,       "Fabrika",
    {25, 50, 100}, {10, 20, 40}, {220, 260, 290}, true,  false },
  { ProfilTuru::KUCUK_ISLETME, "Kucuk isletme",
    {20, 50, 100}, {10, 20, 40}, {180, 220, 260}, false, false },
  { ProfilTuru::KAZAN_DAIRESI, "Kazan dairesi",
    {20, 40, 80},  {10, 15, 25}, {150, 190, 230}, true,  true  },
};

// Simdilik sabit; ileride web arayuzunden secilecek
constexpr ProfilTuru VARSAYILAN_PROFIL = ProfilTuru::KAZAN_DAIRESI;

inline const Profil& profilGetir(ProfilTuru tur) {
  return PROFILLER[static_cast<uint8_t>(tur)];
}