/*
  IrTesti - M5StickS3:n IR-portin kokeilu (sauva-ajanoton vaihe 4)

  Tila 1: VASTAANOTTO (Sumomoto-majakan testi)
    - IR-vastaanotin (GPIO42) kuuntelee kaikkia 38 kHz -signaaleja ESP32:n RMT-lohkolla.
    - Jokainen kehys (pulssijono, jonka jalkeen yli 8 ms tauko) tulostuu sarjaporttiin
      raakana: +merkki/-tauko mikrosekunteina. NEC-koodi tulkitaan, jos sellainen on.
    - Naytolla: kehysten maara, toistotaajuus, viimeisen kehyksen pulssit ja koodi.
    - "Ohitus" = kehysten ryhma, jossa kehysten valit ovat alle 300 ms. Ohituksen kesto
      (ensimmaisesta viimeiseen kehykseen) kertoo tunnistusalueen leveyden:
      leveys = nopeus x kesto (esim. 1 m/s kavely, 300 ms -> 30 cm).

  Tila 2: HEIJASTUS (peili / heijastinkalvo ilman majakkaa)
    - IR-lahetin (GPIO46) lahettaa lyhyita 38 kHz purskeita (600 us) 20 ms valein.
    - Vastaanotin laskee, moniko purske palaa takaisin. Naytolla iso prosenttiluku.
    - Ensin mittaa pohjataso ilman heijastinta (vuotaako lahettimesta suoraan
      vastaanottimeen), sitten heijastin eri etaisyyksilla ja kulmissa.
    - Myos ohitukset tunnistetaan kuten tilassa 1.

  Napit: A = vaihda tila, B = nollaa laskurit, B pitka = purskevali 20 / 50 ms (tila 2).
  Sarjamonitori 115200. Kaiutin on pois paalta: StickS3:n IR-vastaanotto ei toimi,
  jos kaiuttimen vahvistin on paalla. Palaute tulee nayton valahdyksena.

  Kaantaminen: kuten SauvaAjanotto (M5Stack >= 3.2.5, kortti M5StickS3, M5Unified >= 0.2.12).
*/
#include <M5Unified.h>
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "freertos/queue.h"

// ---------------- Asetukset ----------------
#define IR_RX_PIN 42
#define IR_TX_PIN 46
static const uint32_t RX_IDLE_US      = 8000;    // tata pidempi tauko paattaa kehyksen
static const uint32_t PASS_GAP_MS     = 300;     // tata pidempi vali paattaa ohituksen
static const uint16_t BURST_US        = 600;     // heijastustestin purskeen pituus
static const size_t   RX_SYMBOLS      = 128;     // kehyksen enimmaispituus (pulssipareja, ~0,8 s Sumotolla)
static const int      SERIAL_MAX_DUR  = 80;      // montako kestoa kehyksesta tulostetaan

// ---------------- Tyypit (ennen funktioita: Arduino IDE:n prototyypit) ----------------
struct RxEvent {
  int64_t  tDoneUs;   // milloin RMT ilmoitti kehyksen valmistuneen
  size_t   nSym;      // pulssiparien maara
};
struct Passage {      // ohitus = tiheiden kehysten ryhma
  int64_t  firstUs = 0, lastUs = 0;
  uint32_t frames = 0;
  bool     open = false;
};
enum IrMode { MODE_RX = 0, MODE_ECHO = 1 };

// ---------------- Tila ----------------
static IrMode mode = MODE_RX;
static rmt_channel_handle_t rxChan = nullptr, txChan = nullptr;
static rmt_encoder_handle_t copyEnc = nullptr;
static rmt_symbol_word_t rxBuf[RX_SYMBOLS];
static rmt_receive_config_t rxCfg = {};
static QueueHandle_t rxQ;

static uint32_t framesTotal = 0;
static int64_t  lastFrameStartUs = 0;
static float    frameRateHz = 0;          // liukuva toistotaajuus
static String   lastInfo = "-";           // viimeisen kehyksen kuvaus
static String   lastCode = "";
static Passage  pass;
static uint32_t lastPassMs = 0, lastPassFrames = 0, passCount = 0;

// Heijastustesti
static uint32_t burstPeriodMs = 20;
static uint32_t lastBurstMs = 0;
static uint32_t sentWin = 0, recvWin = 0, winStartMs = 0;
static float    echoPct = -1;
static uint32_t sentTotal = 0, recvTotal = 0;

static uint32_t flashUntil = 0;
static M5Canvas canvas(&M5.Display);

// ---------------- RMT ----------------
static bool IRAM_ATTR onRxDone(rmt_channel_handle_t ch, const rmt_rx_done_event_data_t* ed, void* user) {
  BaseType_t woken = pdFALSE;
  RxEvent ev;
  ev.tDoneUs = esp_timer_get_time();
  ev.nSym = ed->num_symbols;
  xQueueSendFromISR(rxQ, &ev, &woken);
  return woken == pdTRUE;
}

static void armRx() {
  rmt_receive(rxChan, rxBuf, sizeof(rxBuf), &rxCfg);
}

static bool setupRx() {
  rmt_rx_channel_config_t c;
  memset(&c, 0, sizeof c);
  c.gpio_num = (gpio_num_t)IR_RX_PIN;
  c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 1000000;               // 1 us / tick
  c.mem_block_symbols = 128;
  if (rmt_new_rx_channel(&c, &rxChan) != ESP_OK) return false;
  rmt_rx_event_callbacks_t cbs;
  memset(&cbs, 0, sizeof cbs);
  cbs.on_recv_done = onRxDone;
  if (rmt_rx_register_event_callbacks(rxChan, &cbs, nullptr) != ESP_OK) return false;
  if (rmt_enable(rxChan) != ESP_OK) return false;
  rxCfg.signal_range_min_ns = 1000;                    // hairiosuodatin
  rxCfg.signal_range_max_ns = RX_IDLE_US * 1000;       // pidempi tauko = kehys valmis
  armRx();
  return true;
}

static bool setupTx() {
  rmt_tx_channel_config_t c;
  memset(&c, 0, sizeof c);
  c.gpio_num = (gpio_num_t)IR_TX_PIN;
  c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 1000000;
  c.mem_block_symbols = 64;
  c.trans_queue_depth = 4;
  if (rmt_new_tx_channel(&c, &txChan) != ESP_OK) return false;
  rmt_carrier_config_t car;
  memset(&car, 0, sizeof car);
  car.frequency_hz = 38000;
  car.duty_cycle = 0.33f;
  if (rmt_apply_carrier(txChan, &car) != ESP_OK) return false;
  rmt_copy_encoder_config_t ec;
  memset(&ec, 0, sizeof ec);
  if (rmt_new_copy_encoder(&ec, &copyEnc) != ESP_OK) return false;
  return rmt_enable(txChan) == ESP_OK;
}

static void sendBurst() {
  static rmt_symbol_word_t sym;
  sym.level0 = 1; sym.duration0 = BURST_US;    // kantoaalto paalla
  sym.level1 = 0; sym.duration1 = 50;
  rmt_transmit_config_t tc;
  memset(&tc, 0, sizeof tc);
  tc.loop_count = 0;
  tc.flags.eot_level = 0;
  if (rmt_transmit(txChan, copyEnc, &sym, sizeof sym, &tc) == ESP_OK) { sentWin++; sentTotal++; }
}

// ---------------- Kehysten kasittely ----------------
static bool nearUs(uint32_t v, uint32_t target) {
  const uint32_t tolPct = 30;
  return v > target * (100 - tolPct) / 100 && v < target * (100 + tolPct) / 100;
}

// NEC: 9 ms merkki, 4,5 ms tauko, 32 bittia (560 us merkki; 560 / 1690 us tauko)
static bool decodeNEC(size_t n, uint32_t& out) {
  if (n < 33) return false;
  if (!nearUs(rxBuf[0].duration0, 9000) || !nearUs(rxBuf[0].duration1, 4500)) return false;
  uint32_t v = 0;
  for (int i = 0; i < 32; i++) {
    uint32_t sp = rxBuf[1 + i].duration1;
    if (nearUs(sp, 1690)) v |= (1UL << i);
    else if (!nearUs(sp, 560)) return false;
  }
  out = v;
  return true;
}

static void closePassage() {
  if (!pass.open) return;
  pass.open = false;
  lastPassMs = (uint32_t)((pass.lastUs - pass.firstUs) / 1000);
  lastPassFrames = pass.frames;
  passCount++;
  Serial.printf("OHITUS %lu: kesto %lu ms, kehyksia %lu, keskikohta t=%.3f s\n",
                (unsigned long)passCount, (unsigned long)lastPassMs, (unsigned long)lastPassFrames,
                (pass.firstUs + pass.lastUs) / 2 / 1e6);
}

static void handleFrame(const RxEvent& ev) {
  size_t n = ev.nSym;
  uint64_t durUs = 0;
  for (size_t i = 0; i < n; i++) durUs += rxBuf[i].duration0 + rxBuf[i].duration1;
  // Kehyksen alku: valmistumishetki - lopputauko - kehyksen kesto
  int64_t startUs = ev.tDoneUs - (int64_t)RX_IDLE_US - (int64_t)durUs;
  if (n == 0) return;

  framesTotal++;
  if (mode == MODE_ECHO) { recvWin++; recvTotal++; }
  if (lastFrameStartUs) {
    float dt = (startUs - lastFrameStartUs) / 1e6f;
    if (dt > 0 && dt < 2.0f) frameRateHz = frameRateHz <= 0 ? 1 / dt : frameRateHz * 0.8f + 0.2f / dt;
  }
  lastFrameStartUs = startUs;

  // Ohitus: alkaa ensimmaisen kehyksen alusta, paattyy viimeisen kehyksen loppuun
  int64_t endUs = startUs + (int64_t)durUs;
  if (pass.open && (startUs - pass.lastUs) > (int64_t)PASS_GAP_MS * 1000) closePassage();
  if (!pass.open) { pass.open = true; pass.firstUs = startUs; pass.frames = 0; }
  pass.lastUs = endUs;
  pass.frames++;

  // Keskimaarainen merkki ja tauko (pulssit yli 1 ms, ilman hairiopiikkeja)
  uint32_t mSum = 0, mN = 0, sSum = 0, sN = 0;
  for (size_t i = 0; i < n; i++) {
    if (rxBuf[i].duration0 > 1000) { mSum += rxBuf[i].duration0; mN++; }
    if (rxBuf[i].duration1 > 1000) { sSum += rxBuf[i].duration1; sN++; }
  }

  uint32_t nec;
  if (decodeNEC(n, nec)) {
    char b[48];
    snprintf(b, sizeof b, "NEC os %02X kom %02X", (unsigned)(nec & 0xFF), (unsigned)((nec >> 16) & 0xFF));
    lastCode = b;
  } else if (n == 1 && nearUs(rxBuf[0].duration0, 9000) && nearUs(rxBuf[0].duration1, 2250)) {
    lastCode = "NEC toisto";
  } else {
    lastCode = "";
  }
  char info[48];
  snprintf(info, sizeof info, "%u puls. %lu ms, %lu/%lu us", (unsigned)n, (unsigned long)(durUs / 1000),
           (unsigned long)(mN ? mSum / mN : 0), (unsigned long)(sN ? sSum / sN : 0));
  lastInfo = info;

  // Sarjaporttiin raakadata (heijastustilassa vain yhteenveto, ettei tulosteita tule 50/s)
  if (mode == MODE_RX) {
    String s = "KEHYS t=" + String(startUs / 1e6, 6) + " n=" + String((unsigned)n) +
               " kesto=" + String((unsigned long)(durUs / 1000)) + "ms merkki~" +
               String((unsigned long)(mN ? mSum / mN : 0)) + " tauko~" + String((unsigned long)(sN ? sSum / sN : 0)) + ":";
    int shown = 0;
    for (size_t i = 0; i < n && shown < SERIAL_MAX_DUR; i++) {
      s += " +" + String((unsigned)rxBuf[i].duration0); shown++;
      if (rxBuf[i].duration1) { s += " -" + String((unsigned)rxBuf[i].duration1); shown++; }
    }
    if (lastCode.length()) s += "  [" + lastCode + "]";
    Serial.println(s);
  }
  flashUntil = millis() + 40;
}

// ---------------- Naytto ----------------
static void draw() {
  const int W = canvas.width(), H = canvas.height();
  bool flash = millis() < flashUntil;
  canvas.fillSprite(flash ? (mode == MODE_RX ? TFT_DARKGREEN : TFT_NAVY) : TFT_BLACK);
  canvas.setFont(&fonts::efontJA_16);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawString(mode == MODE_RX ? "IR VASTAANOTTO" : "IR HEIJASTUS", 2, 1);
  canvas.setTextDatum(top_right);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString("A=tila B=nollaa", W - 2, 1);

  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font7);
  if (mode == MODE_RX) {
    canvas.setTextSize(0.9f);
    canvas.setTextColor(framesTotal ? TFT_GREEN : TFT_DARKGREY);
    canvas.drawString(String((unsigned long)framesTotal), W / 2, 50);
  } else {
    canvas.setTextSize(0.9f);
    canvas.setTextColor(echoPct >= 50 ? TFT_GREEN : (echoPct > 0 ? TFT_ORANGE : TFT_DARKGREY));
    canvas.drawString(echoPct < 0 ? String("--") : String((int)echoPct), W / 2, 50);
  }

  canvas.setFont(&fonts::efontJA_16);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_WHITE);
  int y = 82;
  if (mode == MODE_RX) {
    canvas.drawString("kehyksiä, " + String(frameRateHz, 1) + " /s", 2, y);
    canvas.drawString(lastCode.length() ? lastCode : lastInfo, 2, y + 17);
  } else {
    canvas.drawString("% palasi  " + String((unsigned long)recvTotal) + "/" + String((unsigned long)sentTotal) +
                      "  väli " + String((unsigned long)burstPeriodMs) + " ms", 2, y);
    canvas.drawString(lastInfo, 2, y + 17);
  }
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString(passCount ? "Ohitus " + String((unsigned long)lastPassMs) + " ms, " +
                                    String((unsigned long)lastPassFrames) + " kehystä"
                              : String("Ohitus: -"), 2, H - 18);
  canvas.pushSprite(0, 0);
}

static void resetCounters() {
  framesTotal = 0; frameRateHz = 0; lastFrameStartUs = 0;
  lastInfo = "-"; lastCode = "";
  pass = Passage(); passCount = 0; lastPassMs = 0; lastPassFrames = 0;
  sentWin = recvWin = 0; sentTotal = recvTotal = 0; echoPct = -1; winStartMs = millis();
  Serial.println("# laskurit nollattu");
}

// ---------------- setup / loop ----------------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Speaker.end();                 // kaiuttimen vahvistin pois: muuten IR-vastaanotto ei toimi
  M5.Power.setExtOutput(true);      // IR-lahettimen ja -vastaanottimen virta
  Serial.begin(115200);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(160);
  canvas.setColorDepth(16);
  canvas.createSprite(M5.Display.width(), M5.Display.height());

  rxQ = xQueueCreate(32, sizeof(RxEvent));
  bool okRx = setupRx();
  bool okTx = setupTx();
  Serial.printf("# IrTesti: vastaanotin %s, lahetin %s\n", okRx ? "OK" : "VIRHE", okTx ? "OK" : "VIRHE");
  if (!okRx || !okTx) {
    M5.Display.fillScreen(TFT_RED);
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.drawString(okRx ? "Lahetin: virhe" : "Vastaanotin: virhe", 10, 60);
    delay(3000);
  }
  winStartMs = millis();
}

void loop() {
  M5.update();

  // Vastaanotetut kehykset: kasittele ja viritä vastaanotto heti uudelleen
  RxEvent ev;
  while (xQueueReceive(rxQ, &ev, 0) == pdTRUE) {
    handleFrame(ev);
    armRx();
  }
  // Ohitus paattyy, kun kehyksia ei ole tullut PASS_GAP_MS aikaan
  if (pass.open && esp_timer_get_time() - pass.lastUs > (int64_t)(PASS_GAP_MS + 20) * 1000 + RX_IDLE_US)
    closePassage();

  // Heijastustesti: purske tasavalein, osuus palanneista 1 s ikkunassa
  if (mode == MODE_ECHO) {
    if (millis() - lastBurstMs >= burstPeriodMs) { lastBurstMs = millis(); sendBurst(); }
    if (millis() - winStartMs >= 1000) {
      echoPct = sentWin ? min(100.0f, 100.0f * recvWin / sentWin) : -1;
      Serial.printf("HEIJASTUS %lu/%lu = %.0f %%\n", (unsigned long)recvWin, (unsigned long)sentWin, echoPct);
      sentWin = recvWin = 0;
      winStartMs = millis();
    }
  }

  if (M5.BtnA.wasClicked()) {
    mode = mode == MODE_RX ? MODE_ECHO : MODE_RX;
    resetCounters();
    Serial.println(mode == MODE_RX ? "# tila: VASTAANOTTO" : "# tila: HEIJASTUS");
  }
  if (M5.BtnB.wasHold() && mode == MODE_ECHO) {
    burstPeriodMs = burstPeriodMs == 20 ? 50 : 20;
    Serial.printf("# purskevali %lu ms\n", (unsigned long)burstPeriodMs);
  } else if (M5.BtnB.wasClicked()) {
    resetCounters();
  }

  static uint32_t lastDraw = 0;
  if (millis() - lastDraw >= 50) { lastDraw = millis(); draw(); }
  delay(1);
}
