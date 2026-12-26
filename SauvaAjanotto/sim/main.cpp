#include <sstream>
// Simulaatio: ajaa SauvaAjanotto.ino:n setup()/loop() PC:lla ja tulostaa nayton sisallon.
#include "stubs/sim.h"
#include "stubs/M5Unified.h"
#include "stubs/NimBLEDevice.h"
#include "stubs/WiFi.h"
#include "stubs/HTTPClient.h"
#include "stubs/HTTPUpdate.h"
#define SECRET_SSID1 "TestiPuhelin"
#define SECRET_PASS1 "testi-salasana1"
#define SECRET_SSID2 "TestiKoti"
#define SECRET_PASS2 "testi-salasana2"
#define SECRET_TEAM "TestiTiimi"
#define SECRET_AP_PASS "testi1234"
#include "../SauvaAjanotto.ino"

static int fails = 0;
// Paikallinen aika -> epoch-us (Suomen aika)
static int64_t localEpochUs(int Y, int M, int D, int h, int m, int sec) {
  setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1); tzset();
  struct tm t = {}; t.tm_year = Y - 1900; t.tm_mon = M - 1; t.tm_mday = D; t.tm_hour = h; t.tm_min = m; t.tm_sec = sec; t.tm_isdst = -1;
  return (int64_t)mktime(&t) * 1000000LL;
}
static std::string deviceClock() {   // laitteen kellonaika nyt muodossa tt.mm.ss
  time_t sec = (time_t)(((int64_t)simUs + simWallOffsetUs) / 1000000); struct tm t; localtime_r(&sec, &t);
  char b[16]; snprintf(b, sizeof b, "%02d.%02d.%02d", t.tm_hour, t.tm_min, t.tm_sec); return b;
}
static std::string lastLine(const std::string& path) {
  auto& c = simFiles[path]; if (c.empty()) return ""; size_t e = c.size() - 1; size_t b = c.rfind('\n', e - 1); return c.substr(b == std::string::npos ? 0 : b + 1, e - (b == std::string::npos ? 0 : b + 1));
}
static void serialCmd(const std::string& cmd) { Serial.out.clear(); for (char c : cmd) Serial.in.push_back(c); Serial.in.push_back('\n'); }
static void check(bool ok, const std::string& what) {
  printf("  [%s] %s\n", ok ? "OK " : "VIRHE", what.c_str());
  if (!ok) fails++;
}
static void (*simImuHook)() = nullptr;   // asettaa M5.Imu.a ennen jokaista naytetta
static void runMs(uint64_t ms) {
  uint64_t end = simUs + ms * 1000;
  static uint64_t nextImu = 0;
  while (simUs < end) {
    simBleTick(); loop();
    if (imuRunning && conf.imuHz > 0) {
      if (nextImu + 100000 < simUs) nextImu = simUs;
      while (nextImu <= simUs) { if (simImuHook) simImuHook(); imuStep(); nextImu += 1000000 / conf.imuHz; }
    }
  }
}
static std::string screen() {
  std::string s;
  for (auto& t : canvas.last.texts) { s += "{" + t.text + "|" + colorName(t.color) + "} "; }
  for (auto& sh : canvas.last.shapes) s += "<" + sh + "> ";
  return s;
}
static void check(bool ok, const std::string& what);
// Tarkistaa, etta jokainen teksti mahtuu 240 x 135 -naytolle annetun kiintopisteen mukaan.
static void checkFit() {
  for (auto& t : canvas.last.texts) {
    int fw = t.font == std::string("Font7") ? 32 : (t.font == std::string("efont12") ? 6 : 8);
    int w = (int)std::lround(M5Canvas::utf8len(t.text) * fw * t.size);
    int x0 = t.x;
    if (t.datum == top_right || t.datum == middle_right || t.datum == bottom_right) x0 = t.x - w;
    if (t.datum == top_center || t.datum == middle_center || t.datum == bottom_center) x0 = t.x - w / 2;
    if (x0 < 0 || x0 + w > canvas.width()) check(false, "teksti ei mahdu: '" + t.text + "' (" + std::to_string(w) + " px)");
  }
}
static void show(const char* label) { printf("\n== %s  (t=%.2f s, kirkkaus %d)\n   %s\n", label, simUs / 1e6, M5.Display.bright, screen().c_str()); checkFit(); }
static bool has(const std::string& txt, uint16_t col = 0xFFFF + 0) {
  for (auto& t : canvas.last.texts) if (t.text == txt) return true;
  return false;
}
static bool hasColored(const std::string& txt, uint16_t col) {
  for (auto& t : canvas.last.texts) if (t.text == txt && t.color == col) return true;
  return false;
}
static bool contains(const std::string& part) {
  for (auto& t : canvas.last.texts) if (t.text.find(part) != std::string::npos) return true;
  return false;
}
static void pressAt(double secFromNow) { runMs((uint64_t)(secFromNow * 1000) - 100); simShutterPress(); runMs(160); }  // 160 ms: valahdys (150 ms) ohi
static void clickA() { M5.BtnA.pendClick++; runMs(60); }
static void clickB() { M5.BtnB.pendClick++; runMs(60); }
// Laukaisu ulkoisella kytkimella (G9): keskeytyksen aikaleima kuten ennen etunapilla
static void pressA() { simPin[9] = 0; if (simIsr[9]) simIsr[9](); runMs(60); simPin[9] = 1; if (simIsr[9]) simIsr[9](); runMs(100); }
static void simClearOldSes() { for (auto it = simFiles.begin(); it != simFiles.end();) { if (it->first.rfind("/ses/", 0) == 0 && it->first.rfind("/ses/" + std::to_string(session) + ".", 0) != 0) it = simFiles.erase(it); else ++it; } }
static void simClearSes() { for (auto it = simFiles.begin(); it != simFiles.end();) { if (it->first.rfind("/ses/", 0) == 0) it = simFiles.erase(it); else ++it; } }
static void goLatest() { viewIdx = -1; runMs(60); }
static void simClearImu() { for (auto it = simFiles.begin(); it != simFiles.end();) { if (it->first.rfind("/imu/", 0) == 0) it = simFiles.erase(it); else ++it; } imuJobs.clear(); }
static void holdA() { M5.BtnA.pendHold++; runMs(60); }
static void holdB() { M5.BtnB.pendHold++; runMs(60); }

int main() {
  devSyncOn = false;                       // vanhat testit ilman asetusten synkronointia (oma osio lopussa)
  printf("### fmtTime-reunatapaukset\n");
  const double cases[] = {0, 9.994, 12.345, 59.994, 59.996, 60.0, 95.64, 119.96, 119.97, 3599.96, 3725.4};
  for (double c : cases) printf("  %9.3f -> %s\n", c, fmtTime(c).c_str());
  check(fmtTime(119.97).s.find(":60") == std::string::npos, "fmtTime(119.97) ei tuota ':60'");
  check(fmtTime(59.996).s == "1:00.0", "fmtTime(59.996) -> '1:00.0'");
  check(fmtTime(119.97).s == "2:00.0", "fmtTime(119.97) -> '2:00.0'");
  check(fmtTime(3599.96).s == "1:00:00", "fmtTime(3599.96) -> '1:00:00'");
  check(fmtTime(12.345).s == "12.35" || fmtTime(12.345).s == "12.34", "fmtTime(12.345) kaksi desimaalia");

  printf("\n### Kaynnistys ilman paritettua nappia (kellonaika WiFi/NTP)\n");
  bleSim.advertising = false;
  WiFi.availableSsid = SECRET_SSID1;                                  // puhelimen jaettu yhteys kantamalla
  simTrueOffsetUs = localEpochUs(2026, 12, 5, 11, 59, 0) - (int64_t)simUs;
  setup();
  printf("  WiFi-yritykset: "); for (auto& w : WiFi.tried) printf("%s ", w.c_str()); printf("\n");
  check(WiFi.tried.size() == 1 && WiFi.tried[0] == SECRET_SSID1, "iPhonen jaettu yhteys ensin, yhdisti heti");
  check(simWallSet && !WiFi.on, "kellonaika asetettu NTP:lla, WiFi sammutettu");
  check(simFiles.count("/laps_2026-12-05.csv") == 1, "loki /laps_2026-12-05.csv");
  check(simFiles["/laps_2026-12-05.csv"].rfind("sessio,kierros,aika_s,kokonais_s,kello,huom\n", 0) == 0, "tiedoston ensimmainen rivi = otsikko");
  printf("  BOOT-rivi: %s\n", lastLine("/laps_2026-12-05.csv").c_str());
  runMs(500);
  show("kaynnistys, laukaisin pois paalta");
  check(has("paritus"), "tila 'paritus'");
  check(contains("Paina nappia"), "ohje 'Paina nappia'");

  bleSim.advertising = true;
  runMs(800);
  show("laukaisin heraa");
  check(has("BLE"), "BLE yhdistetty");
  check(simNvs.count("addr") == 1, "osoite tallennettu");

  printf("\n### Testi: kello kay koko ajan\n");
  pressAt(2.0);
  show("1. painallus (kaynnistys)");
  check(contains("Kello k"), "'Kello kay' -teksti");
  check(presses.size() == 1, "1 painallus tallessa");

  pressAt(12.34 - 0.06);
  show("sektori 1");
  check(hasColored("12.34", COL_BEST), "ensimmainen sektori 12.34 violettina (paras)");
  check(hasColored("PARAS", COL_BEST), "alakulmassa 'PARAS'");
  check(has("Kierros 1/1") && !has("Sektori"), "alarivi 'Kierros 1/1', ei 'Sektori'-tekstia");

  runMs(50); simShutterPress(); runMs(60);
  check(lapCount() == 1, "tuplapainallus 0,2 s sisalla hylatty");

  pressAt(95.6 - 0.17);
  show("nousu takaisin lahtoon");
  check(hasColored("1:35.6", TFT_LIGHTGREY), "1:35.6 harmaana");
  check(!contains("Siirtym"), "ei 'Siirtyma'-tekstia");
  check(!contains("PARAS") && !contains("+"), "pitkalle kierrokselle ei eroa");

  canvas.pushes.clear(); M5.Speaker.tones.clear();
  pressAt(11.87 - 0.06); runMs(200);
  show("uusi paras sektori 11.87");
  check(hasColored("11.87", COL_BEST) && hasColored("PARAS -0.47", COL_BEST), "11.87 violettina + 'PARAS -0.47'");
  { bool vio = false, white = false; for (auto& p : canvas.pushes) { if (p.second == COL_BEST) vio = true; if (p.second == TFT_WHITE) white = true; }
    check(vio && !white, "uusi paras valayttaa violetin (ei valkoista)"); }
  { std::string tl; for (auto& t : M5.Speaker.tones) tl += std::to_string(t.second) + "Hz@" + std::to_string((int)((t.first) / 1000 % 100000)) + "ms ";
    printf("  aanet: %s\n", tl.c_str());
    check(M5.Speaker.tones.size() == 2 && M5.Speaker.tones[0].second == 2000 && M5.Speaker.tones[1].second == 2800
          && (M5.Speaker.tones[1].first - M5.Speaker.tones[0].first) >= 85000, "kaksi nousevaa aanta (2000 -> 2800 Hz, ~90 ms valein)"); }
  pressAt(101.2 - 0.26);
  canvas.pushes.clear(); M5.Speaker.tones.clear();
  pressAt(12.05 - 0.06);
  show("4 kierrosta myohemmin");
  check(hasColored("12.05", TFT_GREEN) && has("+0.18"), "12.05 vihreana, ero '+0.18'");
  { bool white = false, vio = false; for (auto& p : canvas.pushes) { if (p.second == TFT_WHITE) white = true; if (p.second == COL_BEST) vio = true; }
    check(white && !vio && M5.Speaker.tones.size() == 1, "tavallinen sektori: valkoinen valahdys, yksi aani"); }
  check(lapCount() == 5, "5 kierrosta");
  check(hasColored("12.05", TFT_GREEN), "uusin 12.05");

  printf("\n### Valkoinen valahdys\n");
  M5.Display.bright = 0; dimmed = true;            // aloitetaan himmeasta naytosta
  canvas.pushes.clear();
  runMs(70000); uint64_t tPress = simUs; simShutterPress(); runMs(250);
  uint64_t wStart = 0, wEnd = 0;
  for (auto& p : canvas.pushes) {
    if (p.second == TFT_WHITE && !wStart) wStart = p.first;
    if (wStart && !wEnd && p.second != TFT_WHITE) wEnd = p.first;
  }
  double delayMs = (wStart - tPress) / 1000.0, durMs = (wEnd - wStart) / 1000.0;
  printf("  valahdys alkoi %.0f ms painalluksesta, kesto %.0f ms, kirkkaus %d\n", delayMs, durMs, M5.Display.bright);
  check(wStart && delayMs <= 5, "valahdys alkaa heti (<= 5 ms)");
  check(durMs >= 148 && durMs <= 156, "valahdyksen kesto noin 150 ms");
  check(M5.Display.bright == BRIGHT_ON, "himmea naytto kirkastui valahdykseen");
  presses.pop_back(); runMs(20);
  canvas.pushes.clear(); runMs(400); simShutterPress(); runMs(200);
  int whites = 0; for (auto& p : canvas.pushes) if (p.second != TFT_BLACK) whites++;
  runMs(50); simShutterPress(); runMs(60);
  int whites2 = 0; for (auto& p : canvas.pushes) if (p.second != TFT_BLACK) whites2++;
  check(whites2 == whites, "tuplapainallus (hylatty) ei valayta");
  presses.pop_back(); runMs(20);

  printf("\n### Selaus kylkinapilla (B laskevasti)\n");
  clickB(); show("B kerran: lopun yhteenveto");
  check(viewIdx == VIEW_SUM_END && has("5 kierr.") && hasColored("paras 11.87", COL_BEST), "uusimmasta -> lopun yhteenveto");
  check(hasColored("12.34", TFT_GREEN) && hasColored("11.87", COL_BEST) && hasColored("1:35.6", TFT_DARKGREY), "sektorit vihrea/violetti, muut harmaa");
  { bool ok = true; for (auto& t : canvas.last.texts) if (t.text == "1:35.6" && !(t.x == 19 && t.y == 29)) ok = false;
    check(ok, "kierros 2 sarakkeessa 1, rivilla 2 (allekkain)"); }
  clickB(); show("B -> kierros 4");
  check(has("Kierros 4/5") && has("1:41.2") && !contains("+"), "B -> kierros 4/5 (1:41.2), ei eroa");
  clickB(); show("B -> paras kierros");
  check(has("Kierros 3/5") && hasColored("11.87", COL_BEST) && has("PARAS -0.47"), "selaus: paras pysyy violettina + 'PARAS -0.47'");
  clickB(); check(has("Kierros 2/5"), "kierros 2/5");
  clickB(); show("B -> ensimmainen kierros");
  check(has("Kierros 1/5") && hasColored("12.34", TFT_CYAN) && has("+0.47"), "kierros 1/5: 12.34 syaanina, '+0.47'");
  clickB(); show("B ensimmaisesta -> uusin");
  check(viewIdx == -1 && has("Kierros 5/5"), "kierroksen 1 jalkeen takaisin uusimpaan (alle 36 kierrosta)");
  clickB(); clickB(); clickB();
  check(has("Kierros 3/5"), "selaus uudelleen 3/5:een");
  pressA(); show("ulkoinen kytkin selauksen aikana");
  check(viewIdx == -1 && has("Kierros 6/6") && srcOf(presses.back()) == SRC_EXT, "kytkin laukaisee ja palauttaa uusimpaan (src ext)");
  check(lastLine(logPath().s).find(",KYTKIN") != std::string::npos, "lokissa KYTKIN");
  presses.pop_back(); runMs(20);
  clickB(); check(viewIdx == VIEW_SUM_END, "B uusimmasta -> lopun yhteenveto"); simShutterPress(); runMs(400);
  check(viewIdx == -1, "painallus yhteenvedossa palauttaa uusimpaan");
  presses.pop_back(); runMs(20);
  { int64_t tA = simUs; pressA(); int64_t got = presses.back();
    check(got == tA, "kytkimen aikaleima keskeytyksesta (ei silmukan viivetta)");
    runMs(100); size_t n0 = presses.size(); pressA(); check(presses.size() == n0, "kytkimen tuplapainallus hylataan");
    presses.pop_back(); runMs(20); }
  { size_t n0 = presses.size(); simIsr[11](); runMs(200); check(presses.size() == n0, "etunappi (A) ei laukaise kierrosta"); }
  { goLatest(); int nl = lapCount();
    clickA(); show("A uusimmasta");
    check(viewIdx == 0 && has("Kierros 1/" + std::to_string(nl)), "A uusimmasta -> kierros 1 (selaa nousevasti)");
    clickA(); check(viewIdx == 1, "A: kierros 1 -> 2");
    while (viewIdx >= 0 && viewIdx < nl - 2) clickA();
    check(viewIdx == nl - 2, "A etenee toiseksi uusimpaan");
    clickA(); check(viewIdx == VIEW_SUM_END, "A toiseksi uusimmasta -> lopun yhteenveto");
    clickA(); check(viewIdx == -1, "A yhteenvedosta -> uusin");
    clickA(); clickB(); check(viewIdx == -1, "B kumoaa A:n (kierros 1 -> uusin)"); }

  printf("\n### Himmennys\n");
  runMs(16000); show("16 s ilman tapahtumia");
  check(M5.Display.bright == BRIGHT_DIM, "naytto himmeni");
  simShutterPress(); runMs(60);
  check(M5.Display.bright == BRIGHT_ON, "painallus kirkastaa");

  printf("\n### Yhteyskatko ja palautus\n");
  int before = lapCount();
  bleSim.connected = false; bleSim.advertising = false;
  runMs(500); show("laukaisin nukahti");
  check(has("NUKKUU"), "tila 'NUKKUU' (yhteys katkesi)");
  bleSim.advertising = true; runMs(800);
  check(has("BLE"), "yhdisti uudelleen");
  pressAt(1.0);
  check(lapCount() == before + 1, "painallus toimii uudelleenyhdistyksen jalkeen, kello ei nollautunut");

  printf("\n### Heratyspainallus ja yllapito\n");
  before = lapCount();
  bleSim.connected = false; bleSim.advertising = false; runMs(500);
  bleSim.advertising = true; runMs(400);
  check(has("BLE"), "yhdisti uudelleen");
  simShutterPress(); runMs(60);              // myohassa saapuva heratyspainallus (< 1 s yhteydesta)
  check(lapCount() == before, "heratyspainallus hylataan");
  pressAt(1.0);
  check(lapCount() == before + 1, "seuraava painallus kirjautuu");
  int i0 = bleSim.info.reads, c0 = bleSim.ctrl.writes, o0 = bleSim.outr.writes, b0 = bleSim.batl.reads;
  runMs(46000);
  printf("  45 s aikana: info %d, ctrl %d, out %d, bat %d\n", bleSim.info.reads - i0, bleSim.ctrl.writes - c0,
         bleSim.outr.writes - o0, bleSim.batl.reads - b0);
  check(bleSim.info.reads - i0 == 3 && bleSim.ctrl.writes - c0 == 3 && bleSim.outr.writes - o0 == 3 &&
        bleSim.batl.reads - b0 == 3, "kaikki yllapitotavat 15 s valein");
  Serial.out.clear(); serialCmd("k 2"); runMs(16000);
  check(Serial.out.find("ctrl:ok") != std::string::npos && Serial.out.find("info:") == std::string::npos,
        "k 2 = vain Control Point");
  serialCmd("k 15"); runMs(20);
  serialCmd("s"); runMs(20);
  check(Serial.out.find("0x2a4c") != std::string::npos && Serial.out.find("0x180f") != std::string::npos, "s listaa palvelut");

  printf("\n### Yhteyskatkon ilmoitus\n");
  runMs(20000);                                       // naytto ehtii himmeta
  bleSim.connected = false; bleSim.advertising = false; runMs(300);
  show("yhteys katkesi");
  check(has("NUKKUU"), "ylarivilla NUKKUU");
  check(M5.Display.bright == BRIGHT_ON, "naytto kirkastui");
  runMs(30000);
  check(M5.Display.bright == BRIGHT_ON, "naytto ei himmene yhteyskatkon aikana");
  bleSim.advertising = true; runMs(400);
  check(has("BLE") && !has("NUKKUU"), "yhdistettya NUKKUU poistuu");

  printf("\n### Kayva kello: kymmenykset\n");
  runMs(1234);
  show("kayva kello 1,3 s jalkeen");
  {
    std::string run;
    for (auto& t : canvas.last.texts) if (t.x == 103) run = t.text;
    printf("  kayva kello: '%s'\n", run.c_str());
    check(!run.empty() && run.size() - run.find('.') == 2, "kayvassa kellossa yksi desimaali");
  }
  const double rc[] = {0.04, 9.99, 59.99, 60.0, 95.67, 3599.99, 3725.4};
  for (double c : rc) printf("  %8.2f -> %s\n", c, fmtRunning(c).c_str());
  check(fmtRunning(59.99).s == "59.9", "fmtRunning(59.99) -> '59.9' (ei pyoristeta ylospain)");
  check(fmtRunning(95.67).s == "1:35.6", "fmtRunning(95.67) -> '1:35.6'");

  printf("\n### Vahinkopainallus (alle 3 s) ei ole sektori\n");
  canvas.pushes.clear();
  pressAt(5.0); runMs(1500); simShutterPress(); runMs(200);
  show("1,5 s kierros");
  check(!hasColored("1.70", COL_BEST) && !contains("PARAS") && !contains("+"), "lyhyt kierros harmaana, ei eroa eika parasta");
  presses.pop_back(); runMs(20);

  printf("\n### A pitka ei tee mitaan\n");
  before = lapCount(); holdA();
  check(lapCount() == before, "A pitka ei peru kierrosta");

  printf("\n### Uusi sessio (ilman vahvistusta)\n");
  uint32_t s0 = session;
  holdB(); show("B pitka");
  check(presses.empty() && session == s0 + 1, "sessio vaihtui ja ajat tyhjenivat heti");

  printf("\n### Pitka sessio: 50 kierrosta\n");
  { int64_t t = esp_timer_get_time();
    presses.push_back(t);
    for (int i = 0; i < 50; i++) { t += (i % 2 == 0 ? 12000000 + i * 37000 : 95000000); presses.push_back(t); }
    viewIdx = VIEW_SUM_START; runMs(60); show("alun yhteenveto, 50 kierrosta");
    check(has("1-36/50"), "alun yhteenveto: kierrokset 1-36");
    viewIdx = VIEW_SUM_END; runMs(60); show("lopun yhteenveto, 50 kierrosta");
    check(has("15-50/50") && has("50"), "lopun yhteenveto: kierrokset 15-50");
    check(hasColored("paras 12.00", COL_BEST) && !has("12.00"), "paras (kierros 1, alueen ulkopuolella) nakyy otsikossa");
    viewIdx = VIEW_SUM_START; runMs(60);
    check(hasColored("12.00", COL_BEST), "alun yhteenvedossa kierros 1 = 12.00 violettina");
    presses.clear(); viewIdx = -1; runMs(60); }

  printf("\n### Lahetys testausappiin\n");
  simClearOldSes();
  {
    auto textX = [](const std::string& t) { for (auto& x : canvas.last.texts) if (x.text.rfind(t, 0) == 0) return x; return DrawItem{}; };
    conf.autoSendS = 0;                              // automaattinen lahetys testataan erikseen
    conf.imuOn = 0; simClearImu();                   // kiihtyvyysdata testataan erikseen
    presses.clear(); viewIdx = -1; upState = UP_IDLE; upSentLaps = 0; upSentSession = 0;
    WiFi.availableSsid = SECRET_SSID1; httpSim.code = 200; httpSim.reqs.clear();
    runMs(400); simShutterPress(); runMs(12340 - 60); simShutterPress(); runMs(95560); simShutterPress(); runMs(11870 - 60); simShutterPress(); runMs(300);
    check(lapCount() == 3, "3 kierrosta lahetettavaksi");
    WiFi.tried.clear();
    clickB(); show("B -> lopun yhteenveto: lahetys alkaa");
    check(upState == UP_CONNECTING && WiFi.on, "yhteenvedon avaus kaynnistaa WiFin");
    check(hasColored("WiFi...", TFT_YELLOW), "otsikossa 'WiFi...'");
    { auto L = textX("3 kierr."), C = textX("Lähetetään..."), R = textX("paras ");
      C = textX("WiFi...");
      int lEnd = L.x + (int)M5Canvas::utf8len(L.text) * 6, cStart = C.x - (int)M5Canvas::utf8len("Lähetetään...") * 3, cEnd = C.x + (int)M5Canvas::utf8len("Lähetetään...") * 3, rStart = R.x - (int)M5Canvas::utf8len(R.text) * 6;
      check(lEnd < cStart && cEnd < rStart, "otsikon kolme tekstia eivat mene paallekkain (pisin tila)"); }
    clickB(); show("B -> kierros, lahetys jatkuu");
    check(uploadActive() && WiFi.on, "yhteenvedosta poistuminen ei sammuta WiFia");
    { bool dot = false; for (auto& sh : canvas.last.shapes) if (sh == "ympyra:kelt") dot = true; check(dot, "paanakymassa keltainen piste lahetyksen ajan"); }
    runMs(8000);
    printf("  verkot: "); for (auto& w : WiFi.tried) printf("%s ", w.c_str()); printf("\n");
    check(httpSim.reqs.size() == 1, "yksi POST-pyynto");
    if (!httpSim.reqs.empty()) {
      auto& r = httpSim.reqs[0];
      printf("  %s\n  x-team-code=%s x-dev=%s\n  %s\n", r.url.c_str(), r.headers["x-team-code"].c_str(), r.headers["x-dev"].c_str(), r.body.c_str());
      check(r.url == "https://suksitesti.onrender.com/api/laps", "osoite SERVER_URL/api/laps");
      check(r.headers["x-team-code"] == SECRET_TEAM && r.headers["x-dev"].rfind("sauva-", 0) == 0, "otsakkeet x-team-code ja x-dev");
      auto r1 = [](double x) { char b[16]; snprintf(b, sizeof b, "%.1f", std::round(x * 10.0) / 10.0); return std::string(b); };
      std::string e1 = "\"t\":" + r1(lapSeconds(0)) + ",", e2 = "\"t\":" + r1(lapSeconds(1)) + ",", e3 = "\"n\":3,\"t\":" + r1(lapSeconds(2)) + ",";
      printf("  odotetut: %s %s %s (todelliset %.3f %.3f %.3f)\n", e1.c_str(), e2.c_str(), e3.c_str(), lapSeconds(0), lapSeconds(1), lapSeconds(2));
      check(r.body.find(e1) != std::string::npos && r.body.find(e2) != std::string::npos && r.body.find(e3) != std::string::npos, "ajat 0,1 s tarkkuudella (pyoristys)");
      check(r.body.find("\"n\":3,") != std::string::npos && r.body.find("\"best\":true,\"src\":\"ble\",\"imu\":") > r.body.find("\"n\":3,") && bestSector() == 2, "paras = kierros 3");
      check(r.body.find("\"sector\":false") != std::string::npos, "nousu merkitty sector:false");
      FILE* f = fopen("/tmp/payload.json", "w"); fputs(r.body.c_str(), f); fclose(f); }
    check(upState == UP_DONE && !WiFi.on, "valmis: WiFi sammui");
    viewIdx = VIEW_SUM_END; runMs(60); show("lopun yhteenveto lahetyksen jalkeen");
    check(hasColored("Lähetetty 3", TFT_GREEN), "otsikossa 'Lähetetty 3'");
    viewIdx = -1; runMs(60);

    httpSim.reqs.clear(); clickB();
    check(httpSim.reqs.empty() && !WiFi.on && upMsg.s == "Lähetetty 3", "ei uusia kierroksia: ei uutta lahetysta");
    goLatest();

    runMs(2000); simShutterPress(); runMs(200);
    clickB(); runMs(8000);
    check(httpSim.reqs.size() == 1 && httpSim.reqs[0].body.find("\"n\":4,") != std::string::npos && httpSim.reqs[0].body.find("\"n\":1,") != std::string::npos, "uusi kierros: koko session tilannekuva (1-4) uudelleen");
    goLatest();

    printf("\n### Lahetyksen keskeytys laukaisimesta\n");
  simClearOldSes();
    upSentLaps = 0; LittleFS.remove(sesOkPath(session).c_str()); httpSim.reqs.clear();
    runMs(400); clickB(); runMs(500);
    check(upState == UP_CONNECTING, "lahetys kaynnissa");
    int lapsBefore = lapCount();
    simShutterPress(); runMs(100); show("laukaisin painettu kesken lahetyksen");
    check(upState == UP_ABORTED && !WiFi.on, "laukaisin keskeyttaa ja sammuttaa WiFin");
    check(lapCount() == lapsBefore + 1 && viewIdx == -1, "painallus tallentui normaalisti");
    runMs(9000);
    check(httpSim.reqs.empty(), "keskeytetty lahetys ei lahettanyt mitaan");

    printf("\n### Palvelinvirhe ja verkon puuttuminen\n");
    httpSim.code = 404; runMs(400); clickB(); runMs(8000); show("palvelin vastaa 404");
    check(hasColored("Virhe 404", TFT_RED) && !WiFi.on, "404 -> 'Virhe 404', WiFi pois");
    goLatest(); httpSim.code = 200;
    WiFi.availableSsid = ""; WiFi.tried.clear(); clickB(); runMs(13000); show("ei verkkoa");
    check(hasColored("Ei verkkoa", TFT_ORANGE) && !WiFi.on && WiFi.tried.size() == 2, "molemmat verkot kokeiltu -> 'Ei verkkoa', WiFi pois");
    goLatest(); WiFi.availableSsid = SECRET_SSID1;

    printf("\n### Sarjakomennot u ja j\n");
    httpSim.reqs.clear(); serialCmd("u"); runMs(8000);
    check(httpSim.reqs.size() == 1, "u lahettaa heti");
    serialCmd("j"); runMs(20);
    check(Serial.out.find("\"laps\":[") != std::string::npos, "j nayttaa viimeisimman JSONin");
  }

  printf("\n### Tallennettu CSV (sarjakomento d)\n");
  serialCmd("d"); runMs(20);
  printf("%s", Serial.out.c_str());
  check(Serial.out.find(",1,12.340,12.340,") != std::string::npos && Serial.out.find(",PARAS") != std::string::npos, "CSV:ssa sektori 12.340 ja PARAS-merkinta");

  printf("\n### Kellonaika jokaisella rivilla\n");
  runMs(400);
  { std::string expect = deviceClock(); simShutterPress(); runMs(60);
    std::string ln = lastLine("/laps_2026-12-05.csv");
    printf("  rivi: %s  (odotettu kello %s)\n", ln.c_str(), expect.c_str());
    check(ln.find("," + expect + ",") != std::string::npos, "rivilla painalluksen kellonaika tt.mm.ss"); }
  { int64_t t = esp_timer_get_time(); std::string expect = deviceClock(); runMs(1500);
    check(clockAt(t).s == expect, "kellonaika lasketaan painalluksen hetkesta, ei kasittelyhetkesta"); }

  printf("\n### Keskiyo: uusi paivan tiedosto\n");
  simWallOffsetUs = localEpochUs(2026, 12, 5, 23, 59, 58) - (int64_t)simUs;
  runMs(400); simShutterPress(); runMs(3000); simShutterPress(); runMs(60);
  printf("  5.12 viimeinen: %s\n  6.12 viimeinen: %s\n", lastLine("/laps_2026-12-05.csv").c_str(), lastLine("/laps_2026-12-06.csv").c_str());
  check(lastLine("/laps_2026-12-05.csv").find(",23.59.5") != std::string::npos, "ennen keskiyota -> 5.12 tiedosto");
  check(simFiles["/laps_2026-12-06.csv"].rfind("sessio,", 0) == 0 && lastLine("/laps_2026-12-06.csv").find(",00.00.0") != std::string::npos, "keskiyon jalkeen -> uusi 6.12 tiedosto otsikolla");

  printf("\n### Ei kellonaikaa -> aikaton loki, sitten aika sarjaportista\n");
  simWallSet = false; simWallOffsetUs = 0;
  runMs(400); simShutterPress(); runMs(60);
  printf("  aikaton: %s\n", lastLine("/laps_aikaton.csv").c_str());
  check(lastLine("/laps_aikaton.csv").find(",--.--.--,") != std::string::npos, "ilman aikaa: /laps_aikaton.csv ja '--.--.--'");
  serialCmd("t 2026-12-07 08:00:00"); runMs(20);
  printf("  %s", Serial.out.c_str());
  runMs(400); simShutterPress(); runMs(60);
  printf("  7.12: %s\n", lastLine("/laps_2026-12-07.csv").c_str());
  check(lastLine("/laps_2026-12-07.csv").find(",08.00.0") != std::string::npos, "sarjaportista asetettu aika kaytossa, uusi tiedosto");
  serialCmd("t 7.12.2026"); runMs(20);
  check(Serial.out.find("muoto:") != std::string::npos, "vaara muoto -> ohje");
  serialCmd("l"); runMs(20);
  printf("%s", Serial.out.c_str());
  check(Serial.out.find("/laps_2026-12-05.csv") != std::string::npos && Serial.out.find("/laps_aikaton.csv") != std::string::npos, "l listaa kaikki lokit");

  printf("\n### Uudelleenkaynnistys (sama NVS)\n");
  presses.clear(); haveSaved = false; bleSim.connected = false;
  setup(); runMs(800);
  check(haveSaved && has("BLE"), "tunnettu nappi yhdistyy automaattisesti");

  printf("\n### Paritus unohdetaan A pohjassa\n");
  bleSim.connected = false; haveSaved = false; M5.BtnA.pressed = true; bleSim.advertising = false;
  setup(); M5.BtnA.pressed = false; runMs(300);
  show("A pohjassa kaynnistyksessa");
  check(simNvs.count("addr") == 0 && !haveSaved && simBondsDeleted == 1, "osoite ja paritukset poistettu");

  printf("\n### IR-majakka (Sumoto: merkki 3,0 ms / tauko 3,5 ms)\n");
  runMs(3000);
  check(irReady && irEnabled, "IR-vastaanotin kaynnissa");
  check(!M5.Speaker.on, "IR-tilassa kaiuttimen vahvistin pois");
  std::vector<std::pair<uint16_t, uint16_t>> sumoto;
  for (int i = 0; i < 15; i++) sumoto.push_back({3000, 3500});
  sumoto.back().second = 0;                                   // kehys 94 ms
  size_t n0 = presses.size();
  int toneOff0 = M5.Speaker.tonesWhileOff;
  int64_t t0 = simUs; simIrFrame(sumoto); runMs(400);
  check(presses.size() == n0 + 1, "ohitus kirjautui kierrokseksi");
  check(presses.back() == t0 + 47000, "aikaleima = ohituksen keskikohta (alku + 47 ms)");
  printf("  loki: %s\n", lastLine(logPath().s).c_str());
  check(lastLine(logPath().s).find(",IR") != std::string::npos || lastLine(logPath().s).find(" IR") != std::string::npos, "lokissa merkinta IR");
  check(M5.Speaker.tonesWhileOff == toneOff0, "aani soi vain vahvistimen ollessa paalla");
  runMs(500);
  check(!M5.Speaker.on, "vahvistin pois aanen jalkeen");
  simIrFrame({{145, 0}}); runMs(400);
  check(presses.size() == n0 + 1, "hairiopiikki (145 us) ei kirjaudu");
  simIrFrame(sumoto); runMs(400);
  check(presses.size() == n0 + 1, "alle 1,5 s edellisesta: ohitus ei kirjaudu");
  runMs(3000);
  std::vector<std::pair<uint16_t, uint16_t>> half(sumoto.begin(), sumoto.begin() + 5);
  half.back().second = 0;
  simIrFrame(half); runMs(100); simIrFrame(half); runMs(400);
  check(presses.size() == n0 + 2, "kaksi kehysta 100 ms valein = yksi ohitus");
  { auto qa = irQual.find(presses[n0]), qb = irQual.find(presses[n0 + 1]);
    check(qa != irQual.end() && qa->second.q == 100 && qa->second.n == 15 && qa->second.ms == 94, "yhtenainen ohitus: laatu 100, 94 ms, 15 pulssia");
    check(qb != irQual.end() && qb->second.q >= 30 && qb->second.q <= 40 && qb->second.n == 10, "katkonainen ohitus: laatu laskee (noin 35), 10 pulssia");
    printf("  laatu alku %d, loppu %d (%d ms)\n", qa->second.q, qb->second.q, qb->second.ms); }
  check(lastLine(logPath().s).find(" q3") != std::string::npos && lastLine(logPath().s).find("ms 10p") != std::string::npos, "lokissa laatu, kesto ja pulssit");
  goLatest(); show("IR-laatu alarivilla");
  check(contains("100/3"), "naytolla alku/loppu-laatu (100/3x)");
  { std::string js = buildPayload().s;
    check(js.find("\"ir_start\":{\"q\":100,\"ms\":94,\"n\":15}") != std::string::npos && js.find("\"ir_end\":{\"q\":3") != std::string::npos,
          "JSONissa ir_start ja ir_end (q, ms, n)"); }
  { std::string js = buildPayload().s; printf("  %s\n", js.c_str());
    check(js.find("\"start_src\":\"ir\"") != std::string::npos && js.find("\"src\":\"ir\"") != std::string::npos,
          "JSONissa majakan ajat src:ir"); }
  serialCmd("i"); runMs(20);
  check(!irEnabled && M5.Speaker.on, "i: IR pois, kaiutin paalle");
  runMs(3000); simIrFrame(sumoto); runMs(400);
  check(presses.size() == n0 + 2, "IR pois: ohitus ei kirjaudu");
  serialCmd("i"); runMs(20);
  check(irEnabled && !M5.Speaker.on, "i: IR takaisin paalle");
  { int64_t tp = esp_timer_get_time(); xQueueSend(pressQ, &tp, 0); } runMs(200);   // napin painallus (BLE-jonon kautta)
  { std::string js = buildPayload().s;
    size_t lastLap = js.rfind("{\"n\":");
    check(lastLap != std::string::npos && js.find("\"src\":\"ble\"", lastLap) != std::string::npos, "napin painallus src:ble"); }

  printf("\n### Asetussivu (B pohjassa kaynnistyksessa)\n");
  M5.BtnB.pressed = true; setup(); M5.BtnB.pressed = false;
  check(cfgMode && WiFi.apSsid == "Ahemokello" && WiFi.apPass == SECRET_AP_PASS, "tukiasema Ahemokello, salasana secrets.h:sta");
  runMs(600); show("asetustila");
  check(has("ASETUKSET") && has("Selain: 192.168.4.1"), "naytolla ohje");
  simWebRequest(web, HTTP_GET, "/", {});
  check(web->lastCode == 200 && web->lastBody.find("name='flash_ms'") != std::string::npos &&
        web->lastBody.find(std::string("value='") + SECRET_SSID2 + "'") != std::string::npos, "sivulla asetukset ja nykyiset arvot");
  check(web->lastBody.find("type='password' id='wifi1_pass'") != std::string::npos, "salasanakentta piilotettu");
  printf("  sivun koko %zu tavua\n", web->lastBody.size());
  simWebRequest(web, HTTP_GET, "/hotspot-detect.html", {});
  check(web->lastCode == 302 && web->lastLocation == "http://192.168.4.1/", "muut osoitteet ohjataan sivulle");
  int r0 = ESP.restarts;
  std::map<std::string, std::string> form;
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (it.type == CT_BOOL) { if (*it.ip) form[it.key] = "1"; }
    else if (it.ip) form[it.key] = std::to_string(*it.ip);
    else form[it.key] = it.sp->s;
  }
  form["flash_ms"] = "200"; form["dim_after_s"] = "99999"; form["wifi2_ssid"] = "Testi<verkko>";
  form.erase("ir_on");                                     // ruksi pois
  simWebRequest(web, HTTP_POST, "/save", form);
  check(conf.flashMs == 200 && conf.dimAfterS == 600 && conf.ssid2.s == "Testi<verkko>" && conf.irOn == 0,
        "tallennus: arvo, raja (600), teksti, ruksi pois");
  check(simNvs["flash_ms"] == "200" && simNvs["ir_on"] == "0", "arvot laitteen muistissa");
  runMs(1700);
  check(ESP.restarts > r0, "tallennuksen jalkeen uudelleenkaynnistys");
  conf = CONF_DEF; cfgMode = false; setup(); runMs(500);
  check(conf.flashMs == 200 && !irEnabled && conf.ssid2.s == "Testi<verkko>", "uudelleenkaynnistyksessa asetukset ladataan");
  check(netCount() == 2 && netSsid(1).s == "Testi<verkko>", "WiFi-verkko 2 asetuksista");
  M5.BtnB.pressed = true; setup(); M5.BtnB.pressed = false;
  simWebRequest(web, HTTP_GET, "/", {});
  check(web->lastBody.find("value='Testi&lt;verkko&gt;'") != std::string::npos, "erikoismerkit koodattu sivulla");
  simWebRequest(web, HTTP_POST, "/reset", {});
  check(conf.flashMs == 150 && conf.irOn == 1 && simNvs.count("flash_ms") == 0, "oletukset palautettu");
  check(conf.ssid2.s == "Testi<verkko>" && simNvs.count("wifi2_ssid"), "WiFi-tunnukset sailyvat oletusten palautuksessa");
  restartAt = 0; r0 = ESP.restarts; clickA();
  check(ESP.restarts > r0, "A poistuu (kaynnistaa uudelleen)");
  cfgMode = false;

  printf("\n### BLE-nappi pois kaytosta\n");
  simNvs["ble_on"] = "0"; conf = CONF_DEF; cfgMode = false;
  bleSim.advertising = true; bleSim.connected = false; bleLostAlert = false;
  int scans0 = simScan.starts;
  setup(); runMs(2000);
  show("BLE pois");
  check(conf.bleOn == 0 && simScan.starts == scans0 && !bleSim.connected, "ei hakua eika yhteytta");
  check(has("ei BLE") && !has("NUKKUU") && !bleLostAlert, "ylarivilla 'ei BLE', ei katkoilmoitusta");
  runMs(30000);
  check(M5.Display.bright == BRIGHT_DIM, "naytto himmenee normaalisti");
  simNvs.erase("ble_on"); conf = CONF_DEF;

  printf("\n### Automaattinen lahetys 65 s laukaisusta\n");
  simClearOldSes();
  conf = CONF_DEF; cfgMode = false; setup(); runMs(500);
  conf.imuOn = 0; simClearImu();
  presses.clear(); viewIdx = -1; upState = UP_IDLE; upSentLaps = 0; upSentSession = 0;
  WiFi.availableSsid = SECRET_SSID1; httpSim.code = 200; httpSim.reqs.clear();
  pressAt(1.0); pressAt(12.0);                          // 1 kierros
  runMs(64000);
  check(httpSim.reqs.empty() && !uploadActive(), "ennen 65 s ei lahetysta");
  runMs(1500);
  check(uploadActive() || httpSim.reqs.size() == 1, "65 s kohdalla lahetys alkaa");
  runMs(8000);
  check(httpSim.reqs.size() == 1 && upState == UP_DONE && !WiFi.on, "lahetetty, WiFi pois");
  runMs(120000);
  check(httpSim.reqs.size() == 1, "ei uutta yritysta ilman uutta laukaisua");
  pressAt(1.0); runMs(64500);
  pressAt(0.2);                                         // laukaisu ennen 65 s: ajastin alkaa alusta
  runMs(30000);
  check(httpSim.reqs.size() == 1, "uusi laukaisu siirtaa lahetysta");
  runMs(40000);
  check(httpSim.reqs.size() == 2, "65 s viimeisesta laukaisusta -> toinen lahetys (koko sessio)");
  WiFi.availableSsid = ""; pressAt(1.0); runMs(66000 + 13000);
  check(upState == UP_FAIL && !WiFi.on, "ei verkkoa: yksi yritys, WiFi pois");
  { size_t n0 = WiFi.tried.size();
    runMs(110000);
    check(WiFi.tried.size() == n0, "ei uutta yritysta ennen 130 s");
    runMs(25000);
    check(WiFi.tried.size() > n0, "toinen yritys 130 s edellisesta");
    size_t n1 = WiFi.tried.size(); runMs(13000);
    runMs(240000);
    check(WiFi.tried.size() == n1, "kolmas yritys ei ennen 260 s");
    WiFi.availableSsid = SECRET_SSID1; httpSim.reqs.clear();
    runMs(25000); runMs(8000);
    check(httpSim.reqs.size() == 1 && upState == UP_DONE, "kolmas yritys 260 s kohdalla onnistuu");
    runMs(600000);
    check(httpSim.reqs.size() == 1, "onnistumisen jalkeen ei uusia yrityksia");
    WiFi.availableSsid = ""; pressAt(1.0); runMs(66000 + 13000);
    size_t n2 = WiFi.tried.size(); pressAt(1.0); runMs(64000);
    check(WiFi.tried.size() == n2, "uusi laukaisu palauttaa viiveen 65 s:iin");
    runMs(2000);
    check(WiFi.tried.size() > n2, "yritys 65 s uudesta laukaisusta");
    runMs(13000);
  }
  WiFi.availableSsid = SECRET_SSID1;


  printf("\n### Kiihtyvyysdata sektoreista\n");
  {
    conf = CONF_DEF; cfgMode = false; simClearImu(); setup(); runMs(500);
    check(imuRunning && imuCap >= 6500, "IMU kaynnissa, puskuri >= 65 s (100 Hz)");
    presses.clear(); viewIdx = -1; upState = UP_IDLE; upSentLaps = 0; upSentSession = 0; conf.autoSendS = 0;
    httpSim.reqs.clear(); httpSim.code = 200; WiFi.availableSsid = SECRET_SSID1;
    auto I32 = [](const std::string& b, size_t o) { return (int32_t)((uint8_t)b[o] | ((uint8_t)b[o+1] << 8) | ((uint8_t)b[o+2] << 16) | ((uint32_t)(uint8_t)b[o+3] << 24)); };
    auto I16 = [](const std::string& b, size_t o) { return (int16_t)((uint8_t)b[o] | ((uint8_t)b[o+1] << 8)); };
    M5.Imu.a[0] = 0.98f; M5.Imu.a[1] = 0.05f; M5.Imu.a[2] = 0.15f;
    pressAt(1.0);                                  // START (BLE)
    int64_t tS = presses.back();
    M5.Imu.a[1] = -0.20f;                           // sektorin aikana jarruttava kiihtyvyys y-akselilla
    runMs(500); pressA();                           // kierros 1 alle 3 s -> ei tiedostoa
    runMs(9840);
    int64_t tS2 = presses.back();
    pressAt(0.1);                                   // kierros 2 ~10 s, etunapista (tA)
    M5.Imu.a[1] = 0.05f;
    runMs(800);
    std::string path = "/imu/s" + std::to_string(session) + "_l2.bin";
    check(!simFiles.count("/imu/s" + std::to_string(session) + "_l1.bin"), "alle 3 s kierroksesta ei tiedostoa");
    check(simFiles.count(path) == 1, "10 s sektorista tiedosto " + path);
    if (simFiles.count(path)) {
      const std::string& b = simFiles[path];
      uint32_t n = (uint32_t)I32(b, 20);
      int32_t lapEnd = I32(b, 32);
      int32_t t0 = I32(b, 64), tl = I32(b, 64 + (n - 1) * 16);
      printf("  koko %zu, naytteita %u, lap_end %.3f s, ensimmainen %.3f s, viimeinen %.3f s, src %d->%d\n", b.size(), n, lapEnd / 1e6, t0 / 1e6, tl / 1e6, b[36], b[37]);
      check(b.compare(0, 4, "SIMU") == 0 && I16(b, 4) == 1 && I16(b, 6) == 64 && I16(b, 18) == 16, "otsake: SIMU, versio 1, 64 + 16 tavua/nayte");
      check((uint32_t)I32(b, 8) == session && I32(b, 12) == 2 && I16(b, 16) == 100, "sessio, kierros 2, 100 Hz");
      check(b.size() == 64 + (size_t)n * 16 && n >= 1090 && n <= 1110, "naytemaara ~ (10 + 2 x 0,5) s x 100 Hz");
      check(std::abs(lapEnd - (int32_t)(presses.back() - tS2)) < 2 && t0 <= -490000 && t0 >= -510000 && tl >= lapEnd + 490000, "aikakohdistus: t=0 alku, lap_end, 0,5 s marginaalit");
      check(b[36] == SRC_EXT && b[37] == SRC_BLE, "lahteet tiedostossa (alku ext, loppu ble)");
      int mid = (int)n / 2;
      check(I16(b, 64 + mid * 16 + 6) == (int16_t)(-0.20f * 4096) && I16(b, 64 + mid * 16 + 4) == (int16_t)(0.98f * 4096), "kiihtyvyys g x 4096 (ay = -0,20 g)");
    }
    { std::string js = buildPayload().s;
      check(js.find("\"n\":2,") != std::string::npos && js.find("\"imu\":true", js.find("\"n\":2,")) != std::string::npos, "JSONissa imu:true kierrokselle 2"); }
    pressAt(70.0); runMs(800);
    check(!simFiles.count("/imu/s" + std::to_string(session) + "_l3.bin"), "70 s kierroksesta (nousu) ei tiedostoa");
    printf("\n### Kiihtyvyysdatan lahetys\n");
  simClearOldSes();
    httpSim.reqs.clear(); clickB(); runMs(15000);
    int nl = 0, ni = 0; std::string imuBody; std::map<std::string, std::string> ih;
    for (auto& r : httpSim.reqs) { if (r.url.find("/api/laps") != std::string::npos) nl++; if (r.url.find("/api/imu") != std::string::npos) { ni++; imuBody = r.body; ih = r.headers; } }
    printf("  pyynnot: laps %d, imu %d\n", nl, ni);
    check(nl == 1 && ni == 1, "ensin /api/laps, sitten /api/imu");
    check(ih["content-type"] == "application/octet-stream" && ih["x-session"] == std::to_string(session) && ih["x-lap"] == "2" && ih["x-team-code"] == SECRET_TEAM, "IMU-otsakkeet");
    check(imuBody.compare(0, 4, "SIMU") == 0 && imuBody.size() > 64, "runko = tiedosto");
    { FILE* f = fopen("/tmp/imu_sample.bin", "wb"); fwrite(imuBody.data(), 1, imuBody.size(), f); fclose(f); }
    check(!simFiles.count(path) && upState == UP_DONE && !WiFi.on, "lahetetty tiedosto poistettu, WiFi pois");
    goLatest();
    pressAt(1.0); M5.Imu.a[1] = -0.1f; pressAt(8.0); runMs(800);
    httpSim.imuCode = 404; httpSim.reqs.clear(); clickB(); runMs(15000); show("IMU-rajapinta puuttuu");
    check(simFiles.count("/imu/s" + std::to_string(session) + "_l5.bin") == 1 && hasColored("IMU-virhe 404", TFT_ORANGE) && !WiFi.on, "404: tiedosto sailyy, 'IMU-virhe 404'");
    goLatest(); httpSim.imuCode = 0;
    conf.imuOn = 0; { pressAt(1.0); pressAt(8.0); runMs(800); }
    check(!simFiles.count("/imu/s" + std::to_string(session) + "_l7.bin"), "imu_on = pois: ei tiedostoa");
    conf.imuOn = 1; simClearImu();
    simNoPsram = true; conf = CONF_DEF; setup(); runMs(200);
    check(imuCap > 0 && imuCap < 6500, "ilman PSRAMia lyhyempi puskuri");
    simNoPsram = false; conf = CONF_DEF; setup(); runMs(200);
  }

  printf("\n### Sauvanisku laukaisuna\n");
  {
    presses.clear(); viewIdx = -1; simClearImu(); conf.poleOn = 1; conf.autoSendS = 0;
    M5.Imu.a[0] = 0.98f; M5.Imu.a[1] = 0.05f; M5.Imu.a[2] = 0.15f;
    auto strike = [&]() { int64_t t = simUs; M5.Imu.a[2] = 4.0f; runMs(15); M5.Imu.a[2] = 0.15f; return t; };
    std::vector<int64_t> st;
    for (int i = 0; i < 6; i++) { st.push_back(strike()); runMs(985); }   // nousu: isku sekunnin valein
    check(presses.empty(), "nousun iskut eivat laukaise");
    int64_t startStrike = st.back();
    runMs(7000);                                     // liuku ilman iskuja (~8 s)
    Serial.out.clear();
    int64_t endStrike = strike(); runMs(300);
    printf("  laukaisut %zu, kierros %.3f s\n", presses.size(), lapCount() ? lapSeconds(lapCount() - 1) : 0.0);
    check(presses.size() == 2 && srcOf(presses[0]) == SRC_POLE && srcOf(presses[1]) == SRC_POLE, "tauon jalkeen: alku- ja loppuisku kirjataan (src pole)");
    check(presses.size() == 2 && std::llabs(presses[0] - startStrike) <= 10000 && std::llabs(presses[1] - endStrike) <= 10000, "iskujen aikaleimat 10 ms tarkkuudella");
    for (int i = 0; i < 5; i++) { strike(); runMs(985); }
    check(presses.size() == 2, "sektorin jalkeiset tiheat iskut eivat laukaise");
    runMs(1500); strike(); runMs(300);
    check(presses.size() == 2, "alle 3 s tauko ei ole sektori");
    runMs(65000); strike(); runMs(300);
    check(presses.size() == 2, "yli 60 s tauko (lepo) ei ole sektori");
    check(simFiles[logPath().s].find(",SAUVA") != std::string::npos, "lokissa SAUVA");
    runMs(900);
    check(simFiles.count("/imu/s" + std::to_string(session) + "_l1.bin") == 1, "sauvaniskusektorista kiihtyvyystiedosto");
    conf.poleOn = 0; { size_t n0 = presses.size(); for (int i = 0; i < 3; i++) { strike(); runMs(4000); } check(presses.size() == n0, "pole_on = pois: iskut eivat laukaise"); }
  }

  printf("\n### Nayton automaattinen kaanto\n");
  {
    M5.Display.setRotation(1); M5.Imu.a[0] = -0.98f; runMs(500);
    check(M5.Display.getRotation() == 1, "ei kaannu ennen 0,8 s");
    runMs(800);
    check(M5.Display.getRotation() == 3, "ylosalaisin -> rotaatio 3");
    M5.Imu.a[0] = 0.1f; runMs(2000);
    check(M5.Display.getRotation() == 3, "epaselva asento (laite vaakatasossa) ei kaanna");
    M5.Imu.a[0] = 0.98f; runMs(1500);
    check(M5.Display.getRotation() == 1, "oikein pain -> rotaatio 1");
    conf.rotInvert = 1; runMs(1500);
    check(M5.Display.getRotation() == 3, "rot_invert kaantaa suunnan");
    conf.rotInvert = 0; conf.rotAuto = 0; M5.Imu.a[0] = -0.98f; runMs(1500);
    check(M5.Display.getRotation() == 1 || M5.Display.getRotation() == 3, "rot_auto pois: ei automaattista kaantoa");
    int r0 = M5.Display.getRotation(); M5.Imu.a[0] = (r0 == 1) ? -0.98f : 0.98f; runMs(1500);
    check(M5.Display.getRotation() == r0, "rot_auto pois: asento ei muutu");
    conf.rotAuto = 1; M5.Imu.a[0] = 0.98f; runMs(1500);
  }

  printf("\n### Shelly BLU (BTHome)\n");
  {
    simNvs.erase("bth"); conf = CONF_DEF; cfgMode = false; simClearImu(); conf.imuOn = 0;
    bleSim.advertising = false; bleSim.connected = false;
    setup(); runMs(500); conf.imuOn = 0;
    presses.clear(); viewIdx = -1; bleLostAlert = false;
    check(!bthLearned && simScan.scanning, "skannaus kaynnissa, Shelly ei viela paritettu");
    simShellyAdv(10, 0x01); runMs(100); show("Shelly paritus");
    check(bthLearned && presses.empty() && !has("Shelly") && simNvs.count("bth"), "ensimmainen painallus parittaa (ei laukaise), osoite tallessa, ylarivilla ei tekstia");
    simShellyAdv(10, 0x01); runMs(50);
    check(presses.empty(), "saman paketin toisto ei laukaise");
    int64_t t1 = simUs; simShellyAdv(11, 0x01); simShellyAdv(11, 0x01); simShellyAdv(11, 0x01); runMs(200);
    check(presses.size() == 1 && presses[0] == t1 - 500000 && srcOf(presses[0]) == SRC_BTHOME, "painallus kirjautuu kerran: ensimmainen paketti - 500 ms korjaus (src bthome)");
    runMs(9800); int64_t t2 = simUs; simShellyAdv(12, 0x01); runMs(200);
    check(presses.size() == 2 && std::llabs(lapSeconds(0) - 10.0) < 0.01, "kierros 10,00 s");
    check(lastLine(logPath().s).find("SHELLY") != std::string::npos, "lokissa SHELLY");
    { int ofs = conf.bthOfsMs; conf.bthOfsMs = 0; runMs(3000); int64_t t3 = simUs; simShellyAdv(30, 0x01); runMs(200);
      check(presses.back() == t3, "korjaus 0 ms: aikaleima = ensimmainen paketti"); conf.bthOfsMs = ofs;
      presses.pop_back(); }
    { std::string js = buildPayload().s; check(js.find("\"src\":\"bthome\"") != std::string::npos, "JSONissa src bthome"); }
    simShellyAdv(13, 0x02); simShellyAdv(14, 0x04); simShellyAdv(15, 0x00); runMs(200);
    check(presses.size() == 2, "tupla-, pitka ja tyhja tapahtuma eivat laukaise");
    runMs(2000); simShellyAdv(16, 0x01, "11:22:33:44:55:66"); runMs(200);
    check(presses.size() == 2, "toisen ihmisen Shelly ei laukaise");
    simShelly.addr = NimBLEAddress("3c:2e:f5:aa:bb:cc", 0); simShelly.svcData = std::string("\x41\x00\x11\x3a\x01", 5);
    simScan.cb->onResult(&simShelly); runMs(200);
    check(presses.size() == 2, "salattu paketti hylataan");
    runMs(120000); show("Shelly, ei HID-yhteytta");
    { bool green = false; for (auto& sh : canvas.last.shapes) if (sh == "ympyra:VIHR") green = true;
      check(!bleLostAlert && !has("NUKKUU") && !has("Shelly") && green, "ei nukkumisvaroitusta, Shelly-yhteys vihrealla pisteella"); }
    conf = CONF_DEF; setup(); runMs(300);
    check(bthLearned, "paritus sailyy uudelleenkaynnistyksessa");
    conf.btnMode = 0; size_t n0 = presses.size(); runMs(2000); simShellyAdv(20, 0x01); runMs(200);
    check(presses.size() == n0, "btn_mode 0 (HID): Shelly ei laukaise");
    conf.btnMode = 1; bleSim.advertising = true; runMs(2000);
    check(!bleSim.connected, "btn_mode 1 (BTHome): HID-laukaisimeen ei yhdisteta");
    conf.btnMode = 2;
    M5.BtnA.pressed = true; setup(); M5.BtnA.pressed = false; runMs(300);
    check(!bthLearned && !simNvs.count("bth"), "A pohjassa kaynnistyksessa unohtaa myos Shellyn");
    bleSim.advertising = false;
  }

  printf("\n### Viivetesti\n");
  {
    simNvs.erase("bth"); conf = CONF_DEF; cfgMode = false; setup(); runMs(500);
    conf.imuOn = 0; presses.clear(); viewIdx = -1; upState = UP_IDLE; httpSim.reqs.clear();
    simShellyAdv(40, 0x01); runMs(200);                       // paritus
    conf.latTest = 1; latReset(); runMs(100); show("Viivetesti alussa");
    check(has("VIIVETESTI") && has("Paina A + nappi"), "viivetestinakyma");
    int pid = 41;
    auto pair = [&](int dMs) {                                // A ja Shelly dMs eri aikaan
      if (dMs >= 0) { simIsr[11](); runMs(dMs); simShellyAdv(pid++, 0x01); }
      else { simShellyAdv(pid++, 0x01); runMs(-dMs); simIsr[11](); }
      runMs(400);
    };
    pair(40);
    check(latSt[SRC_BTHOME].n == 1 && std::fabs(latLastMs - 40.0) < 0.01 && presses.empty(), "A + Shelly 40 ms -> pari 40,0 ms, ei kierrosta");
    pair(-20);
    check(latSt[SRC_BTHOME].n == 2 && std::fabs(latLastMs + 20.0) < 0.01, "Shelly ennen A:ta -> negatiivinen viive");
    pair(60); pair(50);
    { const LatStat& st = latSt[SRC_BTHOME];
      double sd = std::sqrt(st.m2 / (st.n - 1));
      check(st.n == 4 && std::fabs(st.mean - 32.5) < 0.01 && std::fabs(st.mn + 20) < 0.01 && std::fabs(st.mx - 60) < 0.01 && std::fabs(sd - 35.94) < 0.05,
            "tilastot: n 4, ka 32,5, min -20, max 60, hajonta 35,9"); }
    show("Viivetesti 4 paria");
    check(contains("n 4") && contains("ka 32.5") && contains("max 60.0"), "tilastot naytolla");
    simIsr[11](); runMs(1500);
    check(latMissA == 1 && latSt[SRC_BTHOME].n == 4, "A ilman Shellya -> ilman paria");
    simShellyAdv(pid++, 0x01); runMs(1500);
    check(latMissR == 1, "Shelly ilman A:ta -> ilman paria");
    simIsr[11](); runMs(900); simShellyAdv(pid++, 0x01); runMs(1500);
    check(latMissA == 2 && latMissR == 2 && latSt[SRC_BTHOME].n == 4, "yli ikkunan (800 ms) ei pariteta");
    show("Viivetesti, puuttuvia");
    check(contains("A 2, nappi 2"), "puuttuvat naytolla");
    { std::string f = simFiles[latPath().s];
      check(f.find("kello,lahde,viive_ms,tilanne") == 0 && f.find(",bthome,40.0,") != std::string::npos && f.find("A_ilman_paria") != std::string::npos,
            "viive-CSV: otsake, parit, puuttuvat"); }
    { simIsr[11](); runMs(650); simShellyAdv(pid++, 0x04); runMs(1500); }
    check(latSt[SRC_BTHOME_LONG].n == 1 && std::fabs(latLastMs - 650.0) < 0.01 && latSt[SRC_BTHOME].n == 4, "pitka painallus pariutuu omana lahteenaan (650 ms)");
    show("Viivetesti, pitka");
    check(contains("bthome-pitkä"), "naytolla bthome-pitkä");
    conf.poleOn = 1; { simIsr[11](); runMs(8); int64_t ts = simUs; xQueueSend(strikeQ, &ts, 0); runMs(400); conf.poleOn = 0; }
    check(latSt[SRC_POLE].n == 1 && std::fabs(latLastMs - 8.0) < 0.01, "sauvanisku pariutuu A:n kanssa (8 ms)");
    runMs(120000);
    check(httpSim.reqs.empty() && presses.empty(), "viivetestissa ei lahetysta eika kierroksia");
    clickB();
    check(latSt[SRC_BTHOME].n == 0 && latMissA == 0, "B lyhyt nollaa tilastot");
    M5.BtnB.pendHold++; runMs(60);
    check(!conf.latTest && simNvs.count("lat_test"), "B pitka lopettaa viivetestin");
    pressA(); runMs(1000); pressA();
    check(presses.size() == 2, "testin jalkeen A kirjaa taas kierroksia");
  }

  printf("\n### Ulkoinen kytkin G9\n");
  {
    conf = CONF_DEF; cfgMode = false; setup(); runMs(500); conf.imuOn = 0; conf.autoSendS = 0;
    presses.clear(); viewIdx = -1;
    auto edge = [&](int level) { simPin[9] = level; simIsr[9](); };
    auto bouncyPress = [&](int holdMs) {           // painallus varahtelyineen
      edge(0); runMs(1); edge(1); runMs(1); edge(0); runMs(2); edge(1); runMs(1); edge(0);
      runMs(holdMs);
      edge(1); runMs(1); edge(0); runMs(1); edge(1); runMs(3); edge(0); runMs(1); edge(1);
      runMs(100);
    };
    check(simIsr[9] != nullptr, "G9-keskeytys kytketty");
    int64_t t1 = simUs; bouncyPress(80);
    check(presses.size() == 1 && presses[0] == t1 && srcOf(presses[0]) == SRC_EXT, "varahteleva painallus kirjautuu kerran ensimmaisen reunan ajalla (src ext)");
    runMs(9000); int64_t t2 = simUs; bouncyPress(600);
    check(presses.size() == 2 && presses[1] == t2, "pitka painallus: vapautuksen varahtely ei laukaise");
    check(std::llabs(presses[1] - presses[0] - (t2 - t1)) == 0, "kierrosaika suoraan reunojen erotuksesta");
    check(lastLine(logPath().s).find("KYTKIN") != std::string::npos, "lokissa KYTKIN");
    { std::string js = buildPayload().s; check(js.find("\"src\":\"ext\"") != std::string::npos, "JSONissa src ext"); }
    runMs(5000); edge(0); runMs(50); edge(1); runMs(100); edge(0); runMs(50); edge(1); runMs(100);
    check(presses.size() == 3, "alle 0,3 s edellisesta hylataan");
    conf.extOn = 0; runMs(2000); edge(0); runMs(100); edge(1); runMs(100);
    check(presses.size() == 3, "ext_on 0: ei laukaise");
    conf.extOn = 1; runMs(2000);
    conf.latTest = 1; latReset();
    { int64_t tA = simUs; simIsr[11](); runMs(3); int64_t tE = simUs; edge(0); runMs(200); edge(1); runMs(1500);
      check(latSt[SRC_EXT].n == 1 && std::fabs(latLastMs - (tE - tA) / 1000.0) < 0.01, "viivetesti: kytkin pariutuu A:n kanssa (viive = reunojen erotus)"); }
    conf.latTest = 0; latReset();
  }

  printf("\n### Tunnukset ja ohjelmapaivitys\n");
  {
    simNvs.clear(); conf = CONF_DEF; cfgMode = false; setup(); runMs(300);
    check(simNvs.count("wifi1_ssid") && simNvs.count("wifi1_pass") && simNvs.count("team_code") && !simNvs.count("flash_ms"),
          "tunnukset tallennetaan muistiin ensimmaisella kaynnistyksella (muut asetukset eivat)");
    Conf blank = CONF_DEF; blank.ssid1 = ""; blank.pass1 = ""; blank.ssid2 = ""; blank.pass2 = ""; blank.team = "";
    conf = blank; cfgLoad();
    check(conf.ssid1.s == SECRET_SSID1 && conf.team.s == SECRET_TEAM, "julkinen paivitys ilman tunnuksia saa ne muistista");
    conf = CONF_DEF; setup(); runMs(300);
    check(std::string(conf.fwUrl.c_str()) == std::string("https://github.com/") + FW_REPO + "/releases/latest/download", "paivitysosoite GitHub-julkaisuihin");
    WiFi.availableSsid = SECRET_SSID1; httpSim.reqs.clear(); otaSim.urls.clear();
    httpSim.getCode = 200; httpSim.getBody = std::string(FW_VERSION) + "\n";
    bool ok = otaRun();
    check(ok && otaSim.urls.empty() && httpSim.reqs.size() == 1 && httpSim.reqs[0].url.find("/version.txt") != std::string::npos && !WiFi.on,
          "sama versio: ei latausta, WiFi pois");
    httpSim.getBody = "9z"; otaSim.result = HTTP_UPDATE_OK; int r0b = ESP.restarts;
    ok = otaRun();
    check(ok && otaSim.urls.size() == 1 && otaSim.urls[0].find("/firmware.bin") != std::string::npos && ESP.restarts > r0b,
          "uusi versio: firmware.bin ladataan ja laite kaynnistyy uudelleen");
    otaSim.urls.clear(); otaSim.result = HTTP_UPDATE_FAILED; r0b = ESP.restarts;
    ok = otaRun();
    check(!ok && ESP.restarts == r0b && std::string(otaMsg.c_str()).find("epäonnistui") != std::string::npos, "latausvirhe: vanha ohjelma jaa, viesti");
    httpSim.getCode = 404; ok = otaRun();
    check(!ok && std::string(otaMsg.c_str()).find("404") != std::string::npos, "julkaisua ei loydy: HTTP 404 ilmoitetaan");
    WiFi.availableSsid = ""; ok = otaRun();
    check(!ok && std::string(otaMsg.c_str()) == "Ei WiFi-verkkoa", "ei verkkoa: ilmoitus");
    WiFi.availableSsid = SECRET_SSID1; httpSim.getCode = 200; httpSim.getBody = "9z"; otaSim.result = HTTP_UPDATE_OK; otaSim.urls.clear();
    M5.BtnB.pressed = true; setup(); M5.BtnB.pressed = false;
    simWebRequest(web, HTTP_GET, "/", {});
    check(web->lastBody.find("Hae ohjelmapäivitys") != std::string::npos && web->lastBody.find(FW_VERSION) != std::string::npos, "asetussivulla paivityspainike ja versio");
    simWebRequest(web, HTTP_POST, "/ota", {});
    check(simNvs.count("ota_now"), "painike merkitsee paivityksen seuraavaan kaynnistykseen");
    cfgMode = false; setup(); runMs(300);
    check(otaSim.urls.size() == 1 && !cfgPrefs.getBool("ota_now", false), "kaynnistyksessa paivitys ajetaan ja merkinta poistetaan");
    check(web->lastBody.find("confirm('Haetaanko") == std::string::npos, "paivityspainike ilman selaimen vahvistusikkunaa (iPhonen kirjautumisikkuna)");
    otaSim.urls.clear(); simNvs.erase("ota_now"); restartAt = 0;
    M5.BtnB.pressed = true; setup(); runMs(100);
    M5.BtnB.pendHold++; runMs(100);
    check(!simNvs.count("ota_now"), "kaynnistyksen B-pito ei kaynnista paivitysta");
    M5.BtnB.pressed = false; runMs(100);
    { uint32_t r0 = ESP.restarts; M5.BtnB.pendHold++; runMs(600);
      check(cfgPrefs.getBool("ota_now", false) && ESP.restarts > r0, "asetustilassa B pitka: paivitys merkitaan ja laite kaynnistyy"); }
    restartAt = 0; cfgMode = false; setup(); runMs(300);
    check(otaSim.urls.size() == 1, "laitteen napista pyydetty paivitys ajetaan");
    otaSim.result = HTTP_UPDATE_OK; httpSim.getBody = FW_VERSION; WiFi.availableSsid = "";
  }

  printf("\n### Ajat sailyvat sammutuksen yli\n");
  {
    simClearSes(); simClearImu(); conf = CONF_DEF; cfgMode = false; setup(); runMs(300);
    conf.imuOn = 0; presses.clear(); viewIdx = -1; upState = UP_IDLE; httpSim.reqs.clear(); httpSim.code = 200;
    WiFi.availableSsid = "";                        // ei verkkoa: jaa lahettamatta
    uint32_t s1 = session;
    pressA(); runMs(9840); pressA(); runMs(11840); pressA();
    check(simFiles.count("/ses/" + std::to_string(s1) + ".txt"), "sessio tallentuu tiedostoon");
    setup(); runMs(300);                            // sammutus ja kaynnistys
    check(session == s1 + 1 && oldPending, "kaynnistyksessa havaitaan lahettamatta jaanyt sessio");
    SesData d; check(sesLoad(s1, d) && sesLaps(d) == 2 && std::fabs((d.t[1] - d.t[0]) / 1e6 - 10.0) < 0.01 && d.src[0] == SRC_EXT && d.epochMs > 0,
                     "tallennettu sessio: 2 kierrosta, 10,00 s, lahde ja kellonaika");
    WiFi.availableSsid = SECRET_SSID1; httpSim.reqs.clear();
    presses.clear(); pressSrc.clear(); irQual.clear(); imuLaps.clear();   // laitteen RAM tyhjenee sammutuksessa
    runMs(60000);
    check(httpSim.reqs.empty(), "ennen 65 s kaynnistyksesta ei lahetysta");
    runMs(8000); runMs(2000);
    check(httpSim.reqs.size() == 1 && httpSim.reqs[0].body.find("\"session\":" + std::to_string(s1)) != std::string::npos &&
          httpSim.reqs[0].body.find("\"t\":10.0") != std::string::npos && httpSim.reqs[0].body.find("\"clock\":\"--.--.--\"") == std::string::npos,
          "edellinen sessio lahetetaan 65 s kaynnistyksesta (kierrokset ja kellonajat)");
    check(sesSent(s1) == 2 && !oldPending, "lahetetyksi merkitty");
    printf("  %s\n", httpSim.reqs.empty() ? "" : httpSim.reqs[0].body.c_str());
    runMs(200000); check(httpSim.reqs.size() == 1, "ei uudelleenlahetysta");
    pressA(); runMs(5840); pressA(); httpSim.reqs.clear();
    runMs(66000); runMs(10000);
    check(httpSim.reqs.size() == 1 && httpSim.reqs[0].body.find("\"session\":" + std::to_string(session)) != std::string::npos, "nykyinen sessio lahetetaan, vanhaa ei uudelleen");
  }

  printf("\n### Vanhojen sessioiden siivous\n");
  {
    simClearSes(); simClearImu();
    int64_t nowMs = (int64_t)time(nullptr) * 1000;
    auto mk = [&](uint32_t sn, int sectors, int64_t epochMs, int sent) {
      std::string f = "S," + std::to_string(sn) + "," + std::to_string(epochMs) + "\n";
      int64_t t = 0; f += "P,0,6,-1,0,0\n";
      for (int i = 0; i < sectors; i++) { t += 10000000; f += "P," + std::to_string(t) + ",6,-1,0,0\n"; }
      simFiles["/ses/" + std::to_string(sn) + ".txt"] = f;
      if (sent >= 0) simFiles["/ses/" + std::to_string(sn) + ".ok"] = std::to_string(sent);
      LittleFS.mkdir("/ses");
    };
    int64_t old = nowMs - 2LL * 24 * 3600 * 1000, fresh = nowMs - 3600LL * 1000;
    mk(901, 30, old, 30);    // vanhin, lahetetty, vanha -> poistetaan
    mk(902, 40, old, -1);    // lahettamaton -> sailyy
    mk(903, 40, old, 40);    // lahetetty, vanha, mutta 100 uusimman joukossa -> sailyy
    mk(904, 40, old, 40);
    mk(905, 30, fresh, 30);  // uusi
    simFiles["/ses/906.txt"] = "S,906,0\n";   // tyhja sessio -> poistetaan
    simFiles["/ses/890.txt"] = "S,890," + std::to_string(old) + "\nP,0,6,-1,0,0\nP,10000000,6,-1,0,0\n"; simFiles["/ses/890.ok"] = "1";
    session = 1000; sesCleanup();
    check(!simFiles.count("/ses/906.txt"), "tyhja sessio poistetaan");
    check(simFiles.count("/ses/905.txt") && simFiles.count("/ses/904.txt") && simFiles.count("/ses/903.txt"), "100 uusinta sektoria sailyy (905, 904, 903)");
    check(simFiles.count("/ses/902.txt"), "lahettamaton sessio sailyy, vaikka vanha");
    check(!simFiles.count("/ses/901.txt") && !simFiles.count("/ses/901.ok") && !simFiles.count("/ses/890.txt"), "lahetetyt yli vuorokauden vanhat poistetaan 100 sektorin ulkopuolelta");
    mk(880, 10, old, 10); simFiles["/imu/s880_l3.bin"] = "x";
    sesCleanup();
    check(simFiles.count("/ses/880.txt"), "lahettamaton kiihtyvyystiedosto estaa poiston");
    simClearSes(); simClearImu();
  }

  printf("\n### Automaattinen sammutus\n");
  {
    conf = CONF_DEF; cfgMode = false; setup(); runMs(300); conf.imuOn = 0; conf.autoSendS = 0;
    int off0 = M5.Power.offs;
    pressA(); runMs(14 * 60000);
    check(M5.Power.offs == off0, "ennen 15 min ei sammuteta");
    runMs(61000); show("15 min laukaisusta");
    check(contains("Sammutetaan") && M5.Power.offs == off0, "15 min: varoitus 5 s");
    clickB(); runMs(6000);
    check(M5.Power.offs == off0, "nappi varoituksen aikana peruu sammutuksen");
    runMs(15 * 60000 + 6000);
    check(M5.Power.offs == off0 + 1, "15 min ilman toimintaa: sammutus");
    conf.autoOffMin = 0; int off1 = M5.Power.offs; runMs(40 * 60000);
    check(M5.Power.offs == off1, "auto_off_min 0: ei sammutusta");
    conf = CONF_DEF;
  }


  printf("\n### Tasurianalysaattori\n");
  {
    // Synteettinen tasaty\u00f6nt\u00f6: suksen suunta -y (etumerkin tunnistus), painovoima z:lla,
    // sivuheilunta x:lla. Ty\u00f6nt\u00f6 1,2 s v\u00e4lein (50 /min): 300 ms puolisini, liuku -0,40 m/s2.
    conf = CONF_DEF; conf.tasOn = 1; conf.autoSendS = 0; conf.imuOn = 0; cfgMode = false; simClearSes();
    setup(); runMs(300); presses.clear(); pressSrc.clear();
    show("tasuri kaynnistyy");
    check(contains("TASURI") && contains("A kalibroi+aloita"), "tasuritila: otsikko ja ohje");
    check(canvas.width() == 135 && canvas.height() == 240 && M5.Display.getRotation() == 0, "tasuritila: pystynaytto 135 x 240");
    { bool big = false; for (auto& t : canvas.last.texts) if (t.font == std::string("Font7") && t.size >= 0.8f) big = true;
      check(big, "luvut suurella fontilla"); }
    checkFit();
    static uint64_t tasT0 = 0; static bool tasMove = false, tasBump = false; static uint32_t rnd = 1;
    simImuHook = [] {
      float fx = 0, ff = 0;
      if (tasMove) {
        double t = (simUs - tasT0) / 1e6, ph = fmod(t, 1.2);
        ff = -0.40f + (ph < 0.3 ? (float)(3.4 * sin(M_PI * ph / 0.3)) : 0.0f);
        if (tasBump && ph > 0.40 && ph < 0.60) ff += (float)(2.2 * sin(M_PI * (ph - 0.40) / 0.20));   // keho nousee: 200 ms piikki
        if (tasBump && ph > 0.80 && ph < 0.88) ff += (float)(3.0 * sin(M_PI * (ph - 0.80) / 0.08));   // kolahdus: 80 ms
        fx = (float)(0.3 * sin(2 * M_PI * 0.83 * t));
        rnd = rnd * 1103515245u + 12345u; ff += ((int)((rnd >> 16) % 200) - 100) / 1000.0f;   // +-0,1 m/s2 kohinaa
      }
      M5.Imu.a[0] = 0.01f + fx / 9.81f; M5.Imu.a[1] = 0.02f - ff / 9.81f; M5.Imu.a[2] = 0.99f;
    };
    clickA(); show("kalibrointi"); check(contains("Pysy paikallaan"), "A: kalibrointi, pysy paikallaan");
    runMs(1200); check(tasState == TAS_RUN, "1 s paikallaan -> mittaus kaynnissa");
    tasT0 = simUs; tasMove = true; runMs(30000);
    show("tasuri 30 s");
    float r, dv, dec; int n = tasStats(tasDet[tasSel], 5, r, dv, dec, false);
    printf("    tunnistettu %d, %.1f /min, dv %.3f m/s, hidastuvuus %.3f m/s2, akseli %s\n", n, r, dv, dec, tasAxisName(tasDet[tasSel]).c_str());
    check(tasAxisName(tasDet[tasSel]) == "-y", "suksen akseli ja suunta tunnistetaan automaattisesti (-y)");
    check(n >= 24 && n <= 26, "30 s / 1,2 s: 25 tyontoa tunnistettu");
    check(fabs(r - 50) < 1, "tyontotiheys 50 /min");
    check(dv > 0.5 && dv < 0.75, "dv noin 0,6 m/s (tyonnon kiihtyvyyden integraali)");
    check(fabs(dec - 0.40) < 0.04, "hidastuvuus 0,40 m/s2");
    check(contains("50") && contains("0.40"), "naytolla tiheys ja hidastuvuus");
    checkFit();
    conf.tasBig = 1; conf.tasBigEvery = 1; runMs(1250); show("suuret numerot");
    { std::vector<std::string> seen; std::set<std::string> labs; bool big = false;
      for (int i = 0; i < 6; i++) {
        runMs(1200);
        for (auto& t : canvas.last.texts) {
          if (t.font == std::string("Font7")) { if (t.size >= 1.5f && canvas.sizeY >= 3.0f) big = true; seen.push_back(t.text + "|" + colorName(t.color)); }
          else labs.insert(t.text);
        }
      }
      std::string all; for (auto& x : seen) all += x + " ";
      printf("    suuret: %s\n", all.c_str());
      check(big, "suuret numerot: luku tayttaa nayton (leveys >= 1,5x, korkeus >= 3x)");
      check(labs.count("TIHEYS /min") && labs.count("TYÖNTÖ dv m/s") && labs.count("HIDAST. m/s²"), "luku vaihtuu tyonnoittain: tiheys, tyonto, hidastuvuus");
      check(all.find("50|valk") != std::string::npos && all.find(".52|VIHR") != std::string::npos && all.find(".40|PUNA") != std::string::npos,
            "varikoodi: tiheys valkoinen, tyonto vihrea, hidastuvuus punainen (etunolla pois)");
      check(M5.Display.bright == conf.brightOn, "suuret numerot: naytto ei himmene hiihtaessa"); }
    checkFit();
    conf.tasBigEvery = 3; runMs(100);
    { std::vector<std::string> lab;
      for (int i = 0; i < 9; i++) { runMs(1200); for (auto& t : canvas.last.texts) if (t.font != std::string("Font7")) lab.push_back(t.text); }
      int changes = 0; for (size_t i = 1; i < lab.size(); i++) if (lab[i] != lab[i - 1]) changes++;
      check(changes >= 2 && changes <= 3, "tas_big_every 3: luku vaihtuu joka kolmannella tyonnolla (9 tyontoa -> 3 vaihtoa, oli " + std::to_string(changes) + ")"); }
    conf.tasBigEvery = 1; conf.tasBig = 0;
    clickA(); show("ajo pysaytetty");
    check(tasState == TAS_DONE && contains("med "), "A: ajo pysahtyy, naytolla koko ajon mediaanit");
    { TasDet& d = tasDet[tasSel]; float rm, dm, em, ra, da, ea;
      d.done[3].dec = 5.0f; d.done[4].dv = 9.0f;                      // poikkeavat tyonnot
      tasStats(d, 0, rm, dm, em, true); tasStats(d, 0, ra, da, ea, false);
      printf("    med %.3f %.3f  ka %.3f %.3f\n", em, dm, ea, da);
      check(fabs(em - 0.40) < 0.05 && fabs(dm - 0.52) < 0.05 && ea > 0.45 && da > 0.6, "mediaani ei valitä poikkeavista tyonnoista (keskiarvo valittaa)");
      runMs(100); check(contains("0.40") && contains("0.52"), "pysaytetyn ajon naytolla mediaanit"); }
    check(std::abs(tasMid({3, 1, 2}, true) - 2) < 1e-6 && std::abs(tasMid({4, 1, 2, 3}, true) - 2.5) < 1e-6, "mediaani: pariton ja parillinen maara");
    std::string csv; for (auto& f : simFiles) if (f.first.find("/tasuri_") == 0) csv = f.second;
    check(csv.find("kello,ajo,tyonto,vali_s") == 0 && csv.find("MEDIAANI") != std::string::npos && csv.find("KESKIARVO") != std::string::npos && csv.find(",-y") != std::string::npos,
          "tyonnot ja yhteenveto CSV-tiedostoon /tasuri_<pvm>.csv");
    tasMove = false;
    // Lahetys testausappiin heti pysaytyksen jalkeen
    conf.autoSendS = 65; WiFi.availableSsid = SECRET_SSID1; httpSim.code = 200; httpSim.reqs.clear();
    runMs(8000); show("tasuri lahetetty");
    { const HttpReq* tr = nullptr; for (auto& r : httpSim.reqs) if (r.url.find("/api/tasuri") != std::string::npos) tr = &r;
      check(tr != nullptr, "ajo lahetetaan heti pysaytyksen jalkeen: POST /api/tasuri");
      if (tr) {
        printf("    %s...\n", tr->body.substr(0, 330).c_str());
        check(tr->headers.count("x-team-code") && tr->headers.at("x-team-code") == SECRET_TEAM && tr->headers.at("content-type") == "application/json", "otsakkeet: tiimikoodi ja JSON");
        check(tr->body.find("\"run\":1") != std::string::npos && tr->body.find("\"median\":{\"rate\":50.0") != std::string::npos &&
              tr->body.find("\"mean\":{") != std::string::npos && tr->body.find("\"pushes\":[{\"n\":1,") != std::string::npos &&
              tr->body.find("\"gap_s\":null") != std::string::npos && tr->body.back() == '}', "JSON: ajo, mediaani, keskiarvo ja tyonnot (puuttuva arvo null)");
      }
      check(tasPendingCount() == 0 && contains("Lähetetty 1 ajoa"), "lahetetty ajo poistuu jonosta, naytolla kuittaus"); }
    conf.autoSendS = 0;
    clickA(); check(tasState == TAS_RUN && tasRun == 2, "kalibrointi sailyy: A aloittaa ajon 2 heti");
    clickA();
    // B lyhyt: uusi kalibrointi; liike kalibroinnin aikana -> alkaa alusta; valmis -> odottaa A:ta
    clickB(); tasMove = true; tasT0 = simUs; runMs(1500);
    check(tasState == TAS_CAL, "B: uusi kalibrointi, liike -> odottaa paikallaanoloa");
    tasMove = false; runMs(2500);
    check(tasState == TAS_IDLE && tasRun == 2 && tasCalOk, "kalibroinnin jalkeen odottaa A:ta (ajo ei ala itsestaan)");
    runMs(1500); show("kalibroitu, valmis"); check(contains("A aloita, B kalibr."), "naytolla: A aloittaa, B kalibroi uudelleen");
    clickA(); check(tasState == TAS_RUN && tasRun == 3, "A: ajo 3 alkaa uudella kalibroinnilla");
    clickA();
    int off0 = M5.Power.offs; clickA(); runMs(1200); tasMove = true; tasT0 = simUs; runMs(16 * 60000);
    check(M5.Power.offs == off0, "mittauksen aikana ei automaattista sammutusta");
    clickA(); tasMove = false;
    simShutterPress(); pressA(); runMs(500);
    check(presses.empty(), "tasuritilassa BLE-nappi ja ulkoinen kytkin eivat tee kierroksia");
    conf.tasFlip = 1; runMs(100); check(M5.Display.getRotation() == 2 && canvas.width() == 135, "tas_flip: pystynaytto toisin pain");
    // Ylimaaraiset piikit liukuvaiheessa eivat ole tyontoja
    { if (tasState == TAS_RUN) clickA();
      tasBump = true; clickA(); tasMove = true; tasT0 = simUs; runMs(30000); tasMove = false;
      float r, dv, dec; int n = tasStats(tasDet[tasSel], 0, r, dv, dec, true);
      printf("    piikkien kanssa: %d tyontoa, %.1f /min\n", n, r);
      check(n >= 24 && n <= 26 && fabs(r - 50) < 1.5, "liukuvaiheen piikit (200 ms nousu, 80 ms kolahdus) eivat ole tyontoja");
      clickA(); tasBump = false; }
    // Keskeytynyt ajo: tyonnot CSV:hen jo ajon aikana; automaattinen sammutus tallentaa ajon
    { auto csvLines = [] { size_t n = 0; for (auto& f : simFiles) if (f.first.find("/tasuri_") == 0) for (char c : f.second) n += c == '\n'; return n; };
      size_t l0 = csvLines(); int q0 = tasPendingCount(), off0 = M5.Power.offs, run0 = tasRun;
      if (tasState == TAS_RUN) clickA();
      clickA(); tasMove = true; tasT0 = simUs; runMs(30000);
      check(tasState == TAS_RUN && csvLines() >= l0 + 10, "ajon aikana tyonnot jo CSV:ssa (A:ta ei ole painettu)");
      tasMove = false; runMs(16 * 60000);
      check(M5.Power.offs > off0 && tasState == TAS_DONE && tasRun == run0 + 1, "automaattinen sammutus lopettaa ajon");
      check(tasPendingCount() == q0 + 1, "sammutuksessa ajo tallennetaan lahetysjonoon");
      std::string csv; for (auto& f : simFiles) if (f.first.find("/tasuri_") == 0) csv = f.second;
      check(csv.find("," + std::to_string(tasRun) + ",MEDIAANI") != std::string::npos, "sammutuksessa CSV:hen yhteenvetorivit");
      size_t rows = 0; { std::stringstream ss(csv); std::string ln;
        while (std::getline(ss, ln)) { std::stringstream ls(ln); std::string f0, f1, f2;
          std::getline(ls, f0, ','); std::getline(ls, f1, ','); std::getline(ls, f2, ',');
          if (f1 == std::to_string(tasRun) && !f2.empty() && isdigit((unsigned char)f2[0])) rows++; } }
      printf("    rivit %zu\n", rows);
      check(rows >= 24 && rows <= 30, "jokainen tyonto kirjattu kerran (ei tuplarivejä)"); }
    // Epaonnistunut lahetys yritetaan uudelleen 65 s kuluttua; ei lahetysta ajon aikana
    { conf.autoSendS = 65; httpSim.code = 500; httpSim.reqs.clear();
      int before = tasPendingCount();
      clickA(); tasMove = true; tasT0 = simUs; runMs(6000); clickA(); tasMove = false;
      runMs(6000);
      check(tasPendingCount() == before + 1 && httpSim.reqs.size() >= 1, "palvelinvirhe: ajo jaa jonoon");
      httpSim.code = 200; httpSim.reqs.clear();
      clickA(); runMs(70000);
      check(httpSim.reqs.empty(), "ajon aikana ei lahetysta");
      clickA(); runMs(8000);
      check(tasPendingCount() == 0, "pysaytyksen jalkeen jonossa olleet ajot lahetetaan");
      conf.autoSendS = 0; WiFi.availableSsid = ""; }
    { std::string tp; for (auto& f : simFiles) if (f.first.find("/tasuri_") == 0) tp = f.first;
      M5.BtnB.pressed = true; setup(); M5.BtnB.pressed = false;
      simWebRequest(web, HTTP_GET, "/", {});
      check(web->lastBody.find("Tiedostot") != std::string::npos && web->lastBody.find(tp.substr(1)) != std::string::npos, "asetussivulla tiedostolista (tasuri-CSV mukana)");
      simWebRequest(web, HTTP_GET, "/f", {{"n", tp}});
      check(web->lastCode == 200 && web->lastBody.find("kello,ajo,tyonto") == 0, "tiedoston avaus asetussivulta");
      simWebRequest(web, HTTP_GET, "/f", {{"n", "/ses/1.txt"}});
      check(web->lastCode == 404, "muita tiedostoja ei voi avata");
      simWebRequest(web, HTTP_GET, "/fdel", {{"n", tp}});
      check(simFiles.count(tp) && web->lastBody.find("Poistetaanko") != std::string::npos, "poisto kysyy ensin (ei selaimen vahvistusikkunaa)");
      simWebRequest(web, HTTP_POST, "/fdel", {{"n", tp}});
      check(!simFiles.count(tp), "poisto vahvistuksen jalkeen");
      cfgMode = false; restartAt = 0; setup(); runMs(300); presses.clear(); }
    holdB(); check(!conf.tasOn && !cfgPrefs.getInt("tas_on", 0), "B pitka: tasurianalysaattori pois");
    runMs(100); check(canvas.width() == 240 && canvas.height() == 135 && (M5.Display.getRotation() & 1), "tilan jalkeen takaisin vaakanaytto");
    simImuHook = nullptr; conf = CONF_DEF; M5.Imu.a[0] = 0.98f; M5.Imu.a[1] = 0; M5.Imu.a[2] = 0.15f;
  }
  printf("\n### Asetusten paivitys vanhoista oletuksista\n");
  {
    cfgPrefs.putInt("tas_thr_cms", 80); cfgPrefs.putInt("tas_gap_ms", 450); cfgPrefs.putInt("tas_big_every", 3); simNvs.erase("cfg_mig");
    conf = CONF_DEF; cfgLoad();
    check(conf.tasThrCms == 150 && conf.tasBigEvery == 5, "vanha oletuskynnys 80 -> 150, vaihtovali 3 -> 5");
    check(conf.tasMinGapMs == 450, "itse muutettu arvo sailyy");
    cfgPrefs.putInt("tas_thr_cms", 80); conf = CONF_DEF; cfgLoad();
    check(conf.tasThrCms == 80, "paivitys tehdaan vain kerran (myohemmin valittu 80 sailyy)");
    simNvs.erase("tas_thr_cms"); simNvs.erase("tas_gap_ms"); simNvs.erase("tas_big_every"); conf = CONF_DEF;
  }

  printf("\n### Laitekohtaiset asetukset testausapista\n");
  {
    devSyncOn = true; conf = CONF_DEF; cfgMode = false; restartAt = 0; otaSim.urls.clear();
    WiFi.availableSsid = SECRET_SSID1; httpSim.code = 200; httpSim.reqs.clear(); httpSim.routes.clear();
    httpSim.routes["/api/device/status"] = {200, ""};
    httpSim.routes["/api/device/config"] = {200, "{\"rev\":3,\"dev\":\"x\",\"values\":{\"tas_on\":true,\"tas_thr_cms\":220,\"dev_name\":\"Stick \\u00e4 2\","
                                                 "\"team_code\":\"HACK\",\"wifi1_pass\":\"x\",\"server_url\":\"http://evil\",\"tas_big_every\":99,\"unknown\":5,"
                                                 "\"nested\":{\"a\":[1,2]},\"flash_ms\":null}}"};
    httpSim.routes["version.txt"] = {200, "3a\n"};
    std::string team0 = conf.team.c_str();
    uint32_t r0 = ESP.restarts;
    syncAttempts = 0;
    setup(); runMs(300); presses.clear(); pressSrc.clear();
    check(syncPending || uploadActive(), "kaynnistyksessa asetukset haetaan taustalla");
    runMs(12000);
    const HttpReq *st = nullptr, *cg = nullptr;
    for (auto& r : httpSim.reqs) { if (r.url.find("/api/device/status") != std::string::npos) st = &r; if (r.url.find("/api/device/config") != std::string::npos) cg = &r; }
    check(st && cg, "kaynnistyksen jalkeen: POST /api/device/status ja GET /api/device/config");
    if (st) {
      printf("    %s...\n", st->body.substr(0, 260).c_str());
      check(st->body.find("\"schema\":[") != std::string::npos && st->body.find("{\"key\":\"tas_thr_cms\",\"group\":\"Tasurianalysaattori\"") != std::string::npos &&
            st->body.find("\"fw\":\"" FW_VERSION "\"") != std::string::npos && st->body.find("\"mode\":\"ajanotto\"") != std::string::npos,
            "laitetila: versio, tila, arvot ja asetusten kuvaus (lomake appiin)");
      check(st->body.find("team_code") == std::string::npos && st->body.find("wifi1") == std::string::npos && st->body.find(SECRET_PASS1) == std::string::npos &&
            st->body.find(SECRET_TEAM "\"") == std::string::npos, "WiFi-tunnuksia ja tiimikoodia ei lahteta appiin");
      check(st->headers.count("x-team-code") && st->headers.at("x-team-code") == SECRET_TEAM, "tiimikoodi otsakkeessa");
    }
    if (cg) check(cg->url.find("dev=sauva-") != std::string::npos && cg->url.find("rev=0") != std::string::npos, "haku: laitteen tunniste ja nykyinen asetusversio");
    check(conf.tasOn == 1 && conf.tasThrCms == 220 && conf.devName == "Stick ä 2" && cfgPrefs.getInt("cfg_rev", 0) == 3, "appin asetukset kayttoon (tila, kynnys, nimi) ja versio talteen");
    check(conf.tasBigEvery == 10, "arvo rajataan asetuksen rajoihin (99 -> 10)");
    check(std::string(conf.team.c_str()) == team0 && conf.server == CONF_DEF.server && conf.pass1 == String(SECRET_PASS1), "tiimikoodia, salasanoja ja osoitetta ei voi muuttaa etana");
    check(fwAvail == "3a", "uudempi ohjelmaversio havaittu (ilmoitus, ei asennusta)");
    check(otaSim.urls.empty(), "paivitysta ei asenneta automaattisesti");
    check(upState == UP_IDLE && upMsg.length() == 0, "pelkka synkronointi: ei ilmoitusta naytolle");
    runMs(25000);
    check(ESP.restarts >= r0 + 1, "uudet asetukset: laite kaynnistyy uudelleen, kun se on vapaana");
    cfgRestartPending = false;
    // Sama versio: palvelin vastaa 304, ei muutoksia
    httpSim.routes["/api/device/config"] = {304, ""}; httpSim.reqs.clear();
    syncPending = true; runMs(8000);
    check(!cfgRestartPending && conf.tasThrCms == 220, "ei muutoksia (304): asetukset ennallaan");
    // Palvelin nukkuu: uusi yritys 90 s myohemmin, ei virheilmoitusta
    httpSim.routes["/api/device/status"] = {503, ""}; httpSim.reqs.clear();
    syncAttempts = 0; syncPending = true; runMs(8000);
    check(upState == UP_IDLE && syncRetryUs > 0, "palvelin ei vastaa: hiljainen, uusi yritys myohemmin");
    httpSim.routes["/api/device/status"] = {200, ""}; httpSim.reqs.clear();
    runMs(95000);
    bool again = false; for (auto& r : httpSim.reqs) if (r.url.find("/api/device/status") != std::string::npos) again = true;
    check(again && !syncPending, "uusi yritys 90 s kuluttua onnistuu");
    // Ei verkkoa: hiljainen
    WiFi.availableSsid = ""; syncPending = true; runMs(60000);
    { size_t n0 = WiFi.tried.size(); runMs(120000);
      check(WiFi.tried.size() == n0, "ei verkkoa: ei jatkuvia WiFi-yrityksia (akku)"); }
    check(upState == UP_IDLE && upMsg.length() == 0, "ei verkkoa: ei virheilmoitusta");
    // Asetussivulla nimi, tunniste ja paivitystieto
    M5.BtnB.pressed = true; setup(); M5.BtnB.pressed = false; simWebRequest(web, HTTP_GET, "/", {});
    check(web->lastBody.find("Stick ä 2") != std::string::npos && web->lastBody.find("sauva-") != std::string::npos &&
          web->lastBody.find("päivitys 3a saatavilla") != std::string::npos, "asetussivulla nimi, tunniste ja paivitystieto");
    cfgMode = false; restartAt = 0;
    devSyncOn = false; httpSim.routes.clear(); fwAvail = ""; syncPending = false; syncRetryUs = 0;
    for (const char* k : {"cfg_rev", "dev_name", "tas_on", "tas_thr_cms", "tas_big_every"}) simNvs.erase(k);
    conf = CONF_DEF; WiFi.availableSsid = "";
  }

  printf("\n### Muistin automaattinen siivous\n");
  {
    conf = CONF_DEF; conf.autoSendS = 0; cfgMode = false; setup(); runMs(300);
    std::string big(150000, 'x');
    std::string today = std::string(logPath().c_str());
    simFiles["/laps_2026-11-01.csv"] = big; simFiles["/tasuri_2026-11-15.csv"] = big; simFiles["/laps_aikaton.csv"] = big;
    simFiles["/viive_2026-11-20.csv"] = big; simFiles["/tasuri_2026-12-01.csv"] = big;
    simFiles["/laps_2026-12-02.csv"] = big; simFiles["/tasuri_2026-12-03.csv"] = big;
    simFiles["/tasq/s3_r1.json"] = std::string(60000, 'j'); simFiles["/tasq/s12_r2.json"] = std::string(60000, 'j');
    simFiles[today] = std::string(100000, 't');
    int pct0 = storePct();
    runMs(31000);
    int pct1 = storePct();
    printf("    kaytto %d %% -> %d %%\n", pct0, pct1);
    check(pct0 >= 80 && pct1 < 70, "yli 80 %: siivous alle 70 %:iin");
    check(!simFiles.count("/laps_aikaton.csv") && !simFiles.count("/laps_2026-11-01.csv") && simFiles.count("/tasuri_2026-11-15.csv"), "vanhimmat tallennukset poistetaan ensin (aikaton, 1.11.), seuraavat jaavat");
    check(simFiles.count("/tasuri_2026-12-01.csv") && simFiles.count(today) && simFiles.count("/tasq/s12_r2.json"), "uusimmat ja taman paivan tiedosto sailyvat");
    // alle rajan: ei poisteta mitaan
    size_t nf = simFiles.size(); runMs(31000);
    check(simFiles.size() == nf, "alle 80 %: ei poistoja");
    // pelkat tasq-jonot taynna: vanhin jono pois
    for (auto it = simFiles.begin(); it != simFiles.end();) { if (it->first.find("/tasq/") == 0 || it->first.find(".csv") != std::string::npos) it = simFiles.erase(it); else ++it; }
    for (int i = 1; i <= 14; i++) simFiles["/tasq/s20_r" + std::to_string(i) + ".json"] = std::string(90000, 'j');
    storeCleanup();
    check(!simFiles.count("/tasq/s20_r1.json") && simFiles.count("/tasq/s20_r14.json") && storePct() < 70, "lahetysjono: vanhimmat ajot pois, uusimmat jaavat");
    for (auto it = simFiles.begin(); it != simFiles.end();) { if (it->first.find("/tasq/") == 0) it = simFiles.erase(it); else ++it; }
    conf = CONF_DEF;
  }

  printf("\n### Yhteenveto: %s (%d virhetta)\n", fails ? "VIRHEITA" : "kaikki OK", fails);
  return fails ? 1 : 0;
}
