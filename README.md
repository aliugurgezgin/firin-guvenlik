# 🔥 Akıllı Fırın ve Baca Güvenlik Sistemi

ESP32 tabanlı, fabrika, küçük işletme ve kazan daireleri için **gaz, duman ve baca sıcaklığı** takip sistemi. Tehlikeyi algılamakla kalmaz; **nedenini tahmin eder** ve kendi kendine önlem alır: fanı çalıştırır, gaz vanasını kapatır, sesli uyarı verir.

> İskenderun Teknik Üniversitesi, Bilgisayar Programcılığı bitirme projesi · Geliştirme sürüyor (firmware v0.10)

## 📷 Fotoğraflar

| Kutunun dışı | Kutunun içi |
|:---:|:---:|
| <img src="docs/img/kutu-on.jpg" alt="Fotoblok kutunun ön görünümü, havalandırma delikleri ve LED'ler" width="400"> | <img src="docs/img/kutu-ic.jpg" alt="Çatısı açık kutu: üst bölmede gaz sensörleri, ana bölmede ESP32, hoparlör ve bağlantılar" width="260"> |
| **Web paneli** | **MQ-2 ve MQ-7 sensörleri** |
| <img src="docs/img/web-panel.jpg" alt="Telefonda açılan web paneli" width="260"> | <img src="docs/img/mq-sensorler.jpg" alt="Kabloları lehimlenmiş MQ-2 ve MQ-7 gaz sensörleri" width="260"> |

> Paneldeki gaz değerleri simülasyondur, sensör kalibrasyonu henüz yapılmadı. Görüntü alınırken NTC takılı olmadığı için baca sıcaklığı da gerçek bir ölçüm değildir.

## ✨ Ne yapıyor?

- **Gazları ayırt eder:** MQ-7 (karbonmonoksit) ve MQ-2 (yanıcı gaz/duman) birlikte okunur. Hangisi yükseldiğine göre tehlikenin türü belirlenir: CO, yanıcı gaz, duman/yangın, aşırı sıcaklık, su sızıntısı.
- **4 alarm seviyesi:** Normal → Dikkat → Tehlike → Acil. Eşiğin hemen altında dalgalanan değer alarmı sürekli açıp kapatmasın diye histerezis (%90) kullanılır.
- **Fırın durum makinesi:** Baca sıcaklığı ve değişim hızına (°C/dk) bakarak fırının durumunu çıkarır: *kapalı, yakılıyor, normal, sönüyor.*
- **Teşhis:** Alarmı fırının o anki durumuyla birleştirip olası nedeni söyler:
  - baca tıkanıklığı · eksik yanma · dış kaynaklı CO
  - ateşleme hatası · hat kaçağı · yangın şüphesi · baca aşırı ısınma
- **Otomatik tepki:**
  - Röle ile havalandırma fanını çalıştırır.
  - Gaz vanasını kapatır ve **kilitler.** Vana ancak gaz kalmadıysa ve butona 3 saniye basılırsa açılır.
  - Buzzer sireni ve PAM8403 hoparlörle sesli uyarı verir. Butonla 60 saniye susturulabilir.
- **3 ortam profili:** Fabrika, küçük işletme ve kazan dairesi için ayrı eşik değerleri.
- **Simülasyon modu:** Parçalar gelmeden yazılımı test etmek için sensörler yerine sahte veri üretir. Baca sıcaklığı istenirse yine gerçek NTC'den okunabilir.

## 🧰 Donanım

| Parça | Görev | Pin |
|---|---|---|
| ESP32 DevKit | Ana kontrolcü | — |
| MQ-7 | Karbonmonoksit (ısıtıcısı BC337 ile PWM) | GPIO34 / 18 |
| MQ-2 | Yanıcı gaz ve duman | GPIO35 |
| 100K NTC | Baca sıcaklığı | GPIO32 |
| Su sensörü | Sızıntı (kazan dairesi) | GPIO33 |
| 2 kanallı röle | Fan ve gaz vanası | GPIO16 / 17 |
| Buzzer (BC337) | Siren | GPIO19 |
| PAM8403 + hoparlör | Sesli uyarılar (DAC) | GPIO25 |
| 3 LED | Yeşil / sarı / kırmızı durum ışığı | GPIO21 / 22 / 23 |
| Buton | Susturma (kısa) ve vana açma (uzun) | GPIO4 |

Analog sensörler bilerek **ADC1** pinlerine (32–39) bağlandı, çünkü Wi-Fi açıkken ADC2 çalışmıyor.

## 📁 Kod yapısı

```
include/   config.h (pinler, süreler) · profiller.h (eşikler) · alarm.h · firin.h ...
src/
├── main.cpp        # Ana döngü: oku → değerlendir → teşhis → tepki
├── sensorler.cpp   # MQ-7 ısıtma döngüsü, MQ-2, NTC (16 ölçüm ortalaması)
├── alarm.cpp       # Gaz ayırt etme, alarm seviyesi ve tepki kararı
├── firin.cpp       # Fırın durum makinesi ve teşhis
├── roleler.cpp     # Fan ve kilitli vana
├── siren.cpp       # Buzzer
├── ses.cpp         # Hoparlör uyarı sesleri
├── gosterge.cpp    # LED'ler
└── simulasyon.cpp  # Sahte sensör verisi
```

## 🚀 Derleme

1. VS Code'a **PlatformIO** eklentisini kur.
2. Repoyu klonla ve klasörü PlatformIO ile aç.
3. ESP32'yi bağla, **Upload**'a bas. Seri monitör: 115200 baud.
4. Gerçek sensörlerle çalıştırmak için `include/config.h` içinde `SIMULASYON_MODU = false` yap.

Wi-Fi bilgileri gibi gizli ayarlar `include/secrets.h` dosyasında tutulur. Bu dosya `.gitignore` ile repoya eklenmez.

## 🗺️ Yol haritası

- [x] Proje iskeleti, pin ve profil ayarları
- [x] Simülasyon modu
- [x] Gaz ayırt etme ve alarm seviyeleri
- [x] Fırın durum makinesi ve baca teşhisi
- [x] NTC ile gerçek baca sıcaklığı
- [x] Röle ile fan ve kilitli vana
- [x] Hoparlörle sesli uyarılar
- [ ] Çalışanlar için taşınabilir **gaz rozeti** (MQ-7)
- [ ] **ntfy** ile telefona uzaktan alarm bildirimi
- [ ] Manyetik kapı sensörü ve 18650 pil yedeği
- [ ] Profil seçimi için web arayüzü
