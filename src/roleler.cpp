#include "roleler.h"
#include "config.h"

namespace {
  bool fan   = false;
  bool vanaK = false;   // vana kapali mi (kilitli)

  void yaz() {
    digitalWrite(PIN_ROLE_FAN,  fan   ? ROLE_CEKILI : ROLE_BIRAKIK);
    digitalWrite(PIN_ROLE_VANA, vanaK ? ROLE_CEKILI : ROLE_BIRAKIK);
  }
}

namespace Roleler {

void baslat() {
  // Once HIGH yaz, sonra cikis yap: acilista roleler bir an bile cekmesin
  digitalWrite(PIN_ROLE_FAN,  ROLE_BIRAKIK);
  digitalWrite(PIN_ROLE_VANA, ROLE_BIRAKIK);
  pinMode(PIN_ROLE_FAN,  OUTPUT);
  pinMode(PIN_ROLE_VANA, OUTPUT);
}

void guncelle(const Tepki& t) {
  fan = t.fan;
  if (t.vanaKapat) vanaK = true;   // kapanir ama burada asla acilmaz
  yaz();
}

bool fanAcik()    { return fan; }
bool vanaKapali() { return vanaK; }

bool vanaAc(bool gazVar) {
  if (gazVar) return false;        // gaz devam ediyorsa acma
  vanaK = false;
  yaz();
  return true;
}

} // namespace Roleler