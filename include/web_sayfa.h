#pragma once
// Telefonda acilan sayfa. Her saniye /api/durum adresinden veri ceker.
// Internet olmadan calismasi icin hicbir dis dosya (font, kutuphane) kullanmaz.
// Ekrandaki Turkce yazilar burada; ESP32 sadece sayi (kod) gonderir.
const char WEB_SAYFA[] = R"HTML(
<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Fırın Güvenlik Paneli</title>
<style>
  :root { --zemin:#F2F3EF; --kart:#FFFFFF; --cizgi:#D9DCD5; --yazi:#1B1F23; --soluk:#5A626B; }
  * { box-sizing: border-box; }
  body { margin:0; font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
         background:var(--zemin); color:var(--yazi); }
  .kap { max-width:480px; margin:0 auto; padding:16px; display:flex; flex-direction:column; gap:12px; }
  .ust { font-size:13px; font-weight:600; letter-spacing:.06em; text-transform:uppercase; color:var(--soluk); }
  .kart { background:var(--kart); border:1px solid var(--cizgi); border-radius:14px; padding:14px 16px; }
  #seviye { border-radius:14px; padding:18px 16px; color:#fff; }
  #seviye .s { font-size:14px; font-weight:700; letter-spacing:.06em; }
  #seviye .t { font-size:26px; font-weight:700; margin-top:4px; }
  #seviye .d { font-size:15px; margin-top:6px; opacity:.92; line-height:1.4; }
  .NORMAL  { background:#155C3A; } .DIKKAT { background:#9A6A00; }
  .TEHLIKE { background:#B3401A; } .ACIL   { background:#A31F18; }
  .izgara { display:grid; grid-template-columns:1fr 1fr; gap:10px; }
  .olc .e { font-size:13px; color:var(--soluk); }
  .olc .v { font-size:26px; font-weight:700; font-variant-numeric:tabular-nums; }
  .olc .b { font-size:13px; color:var(--soluk); }
  .satir { display:flex; justify-content:space-between; padding:9px 0; border-bottom:1px solid #EEF0EB; font-size:15px; }
  .satir:last-child { border-bottom:none; }
  .acik { color:#B3401A; font-weight:700; } .kapali { color:#155C3A; font-weight:600; }
  button { font:inherit; font-size:14px; min-height:44px; border-radius:10px; border:1px solid #C9CCC5;
           background:#F7F8F5; color:var(--yazi); }
  button.ana { background:var(--yazi); color:#fff; border-color:var(--yazi); font-weight:600; }
  .butonlar { display:grid; grid-template-columns:1fr 1fr; gap:8px; }
  #baglanti { font-size:13px; color:var(--soluk); text-align:center; }
  .not { font-size:12px; color:var(--soluk); line-height:1.4; }
  .pasif { color:var(--soluk); font-weight:400; }
  .profiller { display:grid; grid-template-columns:1fr 1fr 1fr; gap:8px; }
</style>
</head>
<body>
<div class="kap">
  <div class="ust">Fırın Güvenlik Paneli · <span id="profil">-</span></div>

  <div id="seviye" class="NORMAL">
    <div class="s" id="sev">NORMAL</div>
    <div class="t" id="tur">Her şey yolunda</div>
    <div class="d" id="teshis"></div>
  </div>

  <div class="izgara">
    <div class="kart olc"><div class="e">Karbonmonoksit</div><div class="v" id="co">-</div><div class="b">ppm</div></div>
    <div class="kart olc"><div class="e">Yanıcı gaz</div><div class="v" id="yan">-</div><div class="b">% LEL</div></div>
    <div class="kart olc"><div class="e">Baca sıcaklığı</div><div class="v" id="baca">-</div><div class="b" id="egim">°C</div></div>
    <div class="kart olc"><div class="e">Fırın durumu</div><div class="v" id="firin" style="font-size:20px">-</div><div class="b">baca sıcaklığından</div></div>
  </div>

  <div class="kart">
    <div class="satir"><span>Havalandırma fanı</span><span id="fan">-</span></div>
    <div class="satir"><span>Gaz vanası</span><span id="vana">-</span></div>
    <div class="satir"><span>Siren</span><span id="siren">-</span></div>
  </div>

  <div class="kart">
    <div class="satir"><span>Kapı</span><span id="kapi">-</span></div>
    <div class="satir"><span>Su sızıntısı</span><span id="su">-</span></div>
  </div>

  <div class="kart">
    <div class="satir"><span>Elektrik (şebeke)</span><span id="sebeke">-</span></div>
    <div class="satir"><span>Yedek pil</span><span id="pil">-</span></div>
    <div class="satir"><span>İnternet / bildirim</span><span id="internet">-</span></div>
  </div>

  <div class="kart">
    <div class="satir"><span>MQ-2 ham değer</span><span id="mq2">-</span></div>
    <div class="satir"><span>MQ-7 ham değer</span><span id="mq7">-</span></div>
    <div class="satir"><span>Çalışma süresi</span><span id="sure">-</span></div>
  </div>

  <button class="ana" onclick="komut('/api/sustur')">Sireni sustur (60 sn)</button>

  <div class="kart">
    <div class="ust" style="margin-bottom:8px">Kullanım alanı (profil)</div>
    <div class="profiller">
      <button id="p0" onclick="profil(0)">Fabrika</button>
      <button id="p1" onclick="profil(1)">Küçük işletme</button>
      <button id="p2" onclick="profil(2)">Kazan dairesi</button>
    </div>
    <p class="not">Profil, alarm eşiklerini ve kullanılan sensörleri belirler. Seçim cihaz kapanıp açılınca da korunur.</p>
  </div>

  <div class="kart">
    <div class="ust" style="margin-bottom:8px">Test modu · senaryo seç</div>
    <div class="butonlar">
      <button onclick="senaryo(0)">Fırın kapalı</button>
      <button onclick="senaryo(2)">Normal çalışma</button>
      <button onclick="senaryo(3)">Baca tıkanıklığı</button>
      <button onclick="senaryo(4)">Doğalgaz kaçağı</button>
      <button onclick="senaryo(5)">Yangın / duman</button>
      <button onclick="senaryo(1)">Fırın yakılıyor</button>
    </div>
    <p class="not">Aktif senaryo: <b id="senaryo">-</b>. Gaz vanası güvenlik gereği sadece cihazdaki butonla açılır.</p>
  </div>

  <div id="baglanti">Bağlanıyor...</div>
</div>

<script>
// Bu listelerin sirasi ESP32 kodundaki enum siralariyla AYNI olmali
const SEVIYE  = { NORMAL:"NORMAL", DIKKAT:"DİKKAT", TEHLIKE:"TEHLİKE", ACIL:"ACİL" };
const TUR     = ["Her şey yolunda", "Karbonmonoksit", "Yanıcı gaz", "Duman / yangın",
                 "Aşırı baca sıcaklığı", "Su sızıntısı"];
const TESHIS  = ["",
  "Fırın çalışırken CO yükseliyor: baca tıkanıklığı veya geri tepme şüphesi.",
  "Yakma sırasında CO: eksik yanma, hava girişini kontrol edin.",
  "Fırın kapalı ama CO var: kaynak başka bir cihaz olabilir.",
  "Yakma sırasında gaz birikiyor: alev tutmuyor olabilir.",
  "Gaz kaçağı: vana, tesisat veya brülör kontrol edilmeli.",
  "CO ve yanıcı gaz birlikte yükseliyor: yangın / duman şüphesi.",
  "Baca aşırı sıcak: aşırı yakma veya baca yangını riski."];
const FIRIN   = ["KAPALI", "YAKILIYOR", "NORMAL", "SÖNÜYOR"];
const SENARYO = ["Fırın kapalı", "Fırın yakılıyor", "Normal çalışma", "Baca tıkanıklığı",
                 "Doğalgaz kaçağı", "Yangın / duman", "Su sızıntısı", "Kapı açık"];
const PROFIL  = ["Fabrika", "Küçük işletme", "Kazan dairesi"];
function yaz(id, t) { document.getElementById(id).textContent = t; }
function durumYaz(id, aktif, acikYazi, kapaliYazi) {
  const e = document.getElementById(id);
  e.textContent = aktif ? acikYazi : kapaliYazi;
  e.className = aktif ? "acik" : "kapali";
}
async function guncelle() {
  try {
    const r = await fetch("/api/durum");
    const d = await r.json();
    yaz("profil", d.profil);
    const kutu = document.getElementById("seviye");
    kutu.className = d.seviye;
    yaz("sev", SEVIYE[d.seviye]);
    yaz("tur", TUR[d.tur]);
    yaz("teshis", TESHIS[d.teshis]);
    yaz("co", d.co.toFixed(1));
    yaz("yan", d.yanici.toFixed(1));
    yaz("baca", d.baca.toFixed(1));
    yaz("egim", "°C · " + (d.egim >= 0 ? "+" : "") + d.egim.toFixed(1) + " °C/dk");
    yaz("firin", FIRIN[d.firin]);
    durumYaz("fan", d.fan, "ÇALIŞIYOR", "Kapalı");
    durumYaz("vana", d.vana, "KAPATILDI", "Açık");
    durumYaz("siren", d.siren, "ÇALIYOR", "Sessiz");
    yaz("mq2", d.isiniyor ? "ısınıyor..." : d.mq2 + " mV");
    yaz("mq7", d.mq7 >= 0 ? d.mq7 + " mV" : "ölçüm bekleniyor");
    yaz("sure", Math.floor(d.sure / 60) + " dk " + (d.sure % 60) + " sn");
    yaz("senaryo", SENARYO[d.senaryo]);

    // Kapi ve su (profil kullanmiyorsa soluk yazi)
    if (d.kapiModulu) durumYaz("kapi", d.kapi, "AÇIK", "Kapalı");
    else { yaz("kapi", "bu profilde yok"); document.getElementById("kapi").className = "pasif"; }
    if (d.suSensoru) durumYaz("su", d.su, "VAR", "Yok");
    else { yaz("su", "bu profilde yok"); document.getElementById("su").className = "pasif"; }

    // Enerji ve internet
    durumYaz("sebeke", !d.sebeke, "YOK · pilde", "Var");
    if (d.pilVar) {
      yaz("pil", "%" + d.pilYuzde + " · " + d.pilV.toFixed(2) + " V");
      document.getElementById("pil").className = d.pilYuzde <= 20 ? "acik" : "kapali";
    } else { yaz("pil", "ölçülemiyor"); document.getElementById("pil").className = "pasif"; }
    durumYaz("internet", !d.internet, "Bağlı değil", "Bağlı");

    // Aktif profil butonu
    for (let i = 0; i < 3; i++) document.getElementById("p" + i).className = (i === d.profilNo) ? "ana" : "";
    yaz("baglanti", "Bağlı · v" + d.surum);
  } catch (e) {
    yaz("baglanti", "Bağlantı yok: ESP32'nin Wi-Fi ağına bağlı mısın?");
  }
}
function komut(adres) { fetch(adres).then(guncelle); }
function senaryo(no) { komut("/api/senaryo?no=" + no); }
function profil(no) {
  if (confirm(PROFIL[no] + " profiline geçilsin mi? Alarm eşikleri değişecek.")) komut("/api/profil?no=" + no);
}
setInterval(guncelle, 1000);
guncelle();
</script>
</body>
</html>
)HTML";