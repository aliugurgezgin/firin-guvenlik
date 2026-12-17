#include "firin.h"
#include "config.h"

namespace {
  FirinDurumu aktif = FirinDurumu::KAPALI;

  // Egim hesabi icin gereken en az olcum sayisi (saniye).
  // Daha azinda tek bir hatali olcum egimi cok buyuk gosterir (acilistaki -176 C/dk gibi).
  constexpr uint8_t EGIM_MIN_ORNEK = 15;

  // Son EGIM_PENCERE_SN saniyenin sicakliklari (halka tampon)
  float   gecmis[EGIM_PENCERE_SN];
  uint8_t yazmaYeri = 0;
  uint8_t doluluk   = 0;
  float   sonEgim   = 0;

  // Egim: penceredeki TUM olcumlere en uygun dogru (en kucuk kareler).
  // Sadece ilk ve son olcume bakmaktan daha az gurultuye duyarli.
  void egimHesapla(float bacaC) {
    gecmis[yazmaYeri] = bacaC;
    yazmaYeri = (yazmaYeri + 1) % EGIM_PENCERE_SN;
    if (doluluk < EGIM_PENCERE_SN) doluluk++;

    if (doluluk < EGIM_MIN_ORNEK) { sonEgim = 0; return; }

    // En eski olcum: tampon doluysa yazilacak yer, degilse 0. eleman
    uint8_t enEski = (doluluk == EGIM_PENCERE_SN) ? yazmaYeri : 0;
    float sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (uint8_t i = 0; i < doluluk; i++) {
      float x = i;                                         // saniye
      float y = gecmis[(enEski + i) % EGIM_PENCERE_SN];    // sicaklik
      sx += x; sy += y; sxx += x * x; sxy += x * y;
    }
    float n = doluluk;
    float payda = n * sxx - sx * sx;
    sonEgim = (payda > 0) ? (n * sxy - sx * sy) / payda * 60.0f : 0;  // C/sn -> C/dk
  }
}

namespace Firin {

void guncelle(float bacaC) {
  egimHesapla(bacaC);
  if (doluluk < EGIM_MIN_ORNEK) return;   // acilista yeterli olcum yok: durumu degistirme

  float e = sonEgim;
  bool sabit = fabsf(e) < EGIM_SABIT;
  bool sicak = bacaC >= FIRIN_CALISIYOR_C;

  switch (aktif) {
    case FirinDurumu::KAPALI:
      if (e > EGIM_YUKSELIS)       aktif = FirinDurumu::YAKILIYOR;
      else if (sicak && sabit)     aktif = FirinDurumu::NORMAL;   // sistem firin yanarken acildiysa
      break;

    case FirinDurumu::YAKILIYOR:
      if (e < EGIM_DUSUS)          aktif = FirinDurumu::SONUYOR;
      else if (sabit)              aktif = sicak ? FirinDurumu::NORMAL : FirinDurumu::KAPALI;
      break;

    case FirinDurumu::NORMAL:
      if (e > EGIM_YUKSELIS)       aktif = FirinDurumu::YAKILIYOR;
      else if (e < EGIM_DUSUS)     aktif = FirinDurumu::SONUYOR;
      break;

    case FirinDurumu::SONUYOR:
      if (e > EGIM_YUKSELIS)       aktif = FirinDurumu::YAKILIYOR;  // yeniden yakildi
      else if (sabit)              aktif = sicak ? FirinDurumu::NORMAL : FirinDurumu::KAPALI;
      break;
  }
}

FirinDurumu durum() { return aktif; }
float egim()        { return sonEgim; }

Teshis teshisKoy(const AlarmDurumu& a) {
  if (a.seviye == AlarmSeviyesi::NORMAL) return Teshis::YOK;

  switch (a.tur) {
    case TehlikeTuru::KARBONMONOKSIT:
      if (aktif == FirinDurumu::KAPALI)    return Teshis::DIS_KAYNAKLI_CO;
      if (aktif == FirinDurumu::YAKILIYOR) return Teshis::EKSIK_YANMA;
      return Teshis::BACA_TIKANIKLIGI;     // NORMAL veya SONUYOR iken

    case TehlikeTuru::YANICI_GAZ:
      if (aktif == FirinDurumu::YAKILIYOR) return Teshis::ATESLEME_HATASI;
      return Teshis::HAT_KACAGI;

    case TehlikeTuru::DUMAN_YANGIN:   return Teshis::YANGIN_SUPHESI;
    case TehlikeTuru::ASIRI_SICAKLIK: return Teshis::BACA_ASIRI_ISINMA;
    default:                          return Teshis::YOK;
  }
}

const char* durumAdi(FirinDurumu d) {
  switch (d) {
    case FirinDurumu::KAPALI:    return "KAPALI";
    case FirinDurumu::YAKILIYOR: return "YAKILIYOR";
    case FirinDurumu::NORMAL:    return "NORMAL";
    case FirinDurumu::SONUYOR:   return "SONUYOR";
  }
  return "?";
}

const char* teshisMetni(Teshis t) {
  switch (t) {
    case Teshis::YOK:               return "-";
    case Teshis::BACA_TIKANIKLIGI:  return "Firin calisirken CO yukseliyor: baca tikanikligi / geri tepme supheli";
    case Teshis::EKSIK_YANMA:       return "Yakma sirasinda CO: eksik yanma, hava girisini kontrol edin";
    case Teshis::DIS_KAYNAKLI_CO:   return "Firin kapali ama CO var: kaynak baska bir cihaz olabilir";
    case Teshis::ATESLEME_HATASI:   return "Yakma sirasinda gaz birikiyor: alev tutmuyor olabilir";
    case Teshis::HAT_KACAGI:        return "Gaz kacagi: vana, tesisat veya brulor kontrol edilmeli";
    case Teshis::YANGIN_SUPHESI:    return "CO ve yanici gaz birlikte yukseliyor: yangin / duman supheli";
    case Teshis::BACA_ASIRI_ISINMA: return "Baca asiri sicak: asiri yakma veya baca yangini riski";
  }
  return "?";
}

} // namespace Firin