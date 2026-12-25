#pragma once
#include "sim.h"

// ---------- varit, fontit, datumit ----------
enum : uint16_t {
  TFT_BLACK = 0x0000, TFT_WHITE = 0xFFFF, TFT_GREEN = 0x07E0, TFT_YELLOW = 0xFFE0, TFT_ORANGE = 0xFDA0,
  TFT_RED = 0xF800, TFT_LIGHTGREY = 0xD69A, TFT_DARKGREY = 0x7BEF, TFT_CYAN = 0x07FF, TFT_SILVER = 0xC618,
  TFT_MAROON = 0x7800, TFT_NAVY = 0x000F
};
inline const char* colorName(uint16_t c) {
  switch (c) {
    case TFT_BLACK: return "musta"; case TFT_WHITE: return "valk"; case TFT_GREEN: return "VIHR";
    case TFT_YELLOW: return "kelt"; case TFT_ORANGE: return "oranssi"; case TFT_RED: return "PUNA";
    case TFT_LIGHTGREY: return "vhar"; case TFT_DARKGREY: return "thar"; case TFT_CYAN: return "syaani";
    case TFT_SILVER: return "hopea"; case 0xB01F: return "VIOLETTI"; case TFT_MAROON: return "viininp"; case TFT_NAVY: return "laivastons";
  }
  return "?";
}
struct IFont { const char* name; int w; int h; };
namespace fonts { inline IFont Font7{"Font7", 32, 48}; inline IFont Font2{"Font2", 8, 16}; inline IFont efontJA_16{"efont16", 8, 16}; inline IFont efontJA_12{"efont12", 6, 12}; }
enum textdatum_t { top_left, top_center, top_right, middle_left, middle_center, middle_right, bottom_left, bottom_center, bottom_right };

// ---------- naytto ----------
struct DisplaySim {
  int rot = 0; int bright = 0;
  void setRotation(int r) { rot = r; }
  int getRotation() const { return rot; }
  void setBrightness(int b) { bright = b; }
  int width() const { return rot & 1 ? 240 : 135; }
  int height() const { return rot & 1 ? 135 : 240; }
};

struct DrawItem { std::string text; uint16_t color; int x, y; float size; std::string font; textdatum_t datum; };
struct Frame { std::vector<DrawItem> texts; std::vector<std::string> shapes; };

class M5Canvas {
 public:
  explicit M5Canvas(DisplaySim*) {}
  Frame cur, last;
  int w = 0, h = 0; const IFont* font = &fonts::Font2; float size = 1; textdatum_t datum = top_left; uint16_t color = TFT_WHITE;
  int frames = 0; uint16_t bg = TFT_BLACK; std::vector<std::pair<uint64_t,uint16_t>> pushes;
  void setColorDepth(int) {}
  void createSprite(int W, int H) { w = W; h = H; }
  void deleteSprite() { w = h = 0; }
  int width() const { return w; }
  int height() const { return h; }
  void fillSprite(uint16_t c) { cur = Frame(); bg = c; }
  void setFont(const IFont* f) { font = f; }
  void setTextSize(float s) { size = s; }
  void setTextSize(float sx, float sy) { size = sx; sizeY = sy; } float sizeY = 1;
  void setTextDatum(textdatum_t d) { datum = d; }
  void setTextColor(uint16_t c) { color = c; }
  int textWidth(const String& t) const { return (int)std::lround(utf8len(t.s) * font->w * size); }
  void drawString(const String& t, int x, int y) { cur.texts.push_back({t.s, color, x, y, size, font->name, datum}); }
  void drawString(const char* t, int x, int y) { drawString(String(t), x, y); }
  void fillCircle(int x, int y, int r, uint16_t c) { cur.shapes.push_back(std::string("ympyra:") + colorName(c)); }
  void fillTriangle(int, int, int, int, int, int, uint16_t c) { cur.shapes.push_back(std::string("kolmio:") + colorName(c)); }
  void drawFastHLine(int, int, int, uint16_t) {}
  void fillRoundRect(int, int, int, int, int, uint16_t c) { cur.shapes.push_back(std::string("laatikko:") + colorName(c)); }
  void drawRect(int, int, int, int, uint16_t c) { cur.shapes.push_back(std::string("reunus:") + colorName(c)); }
  void pushSprite(int, int) { last = cur; frames++; pushes.push_back({simUs, bg}); }
  static size_t utf8len(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
};

// ---------- napit ----------
struct ButtonSim {
  bool pressed = false; int pendClick = 0, pendHold = 0; bool click = false, hold = false; uint32_t holdThresh = 500;
  void setHoldThresh(uint32_t ms) { holdThresh = ms; }
  bool wasClicked() const { return click; }
  bool wasHold() const { return hold; }
  bool isPressed() const { return pressed; }
  void tick() { click = pendClick > 0; if (click) pendClick--; hold = pendHold > 0; if (hold) pendHold--; }
};

struct SpeakerSim {
  std::vector<std::pair<uint64_t, int>> tones;
  bool on = true; int begins = 0, ends = 0; int tonesWhileOff = 0;
  void setVolume(int) {}
  void begin() { on = true; begins++; }
  void end() { on = false; ends++; }
  void tone(float f, uint32_t) { tones.push_back({simUs, (int)f}); if (!on) tonesWhileOff++; }
};
struct ImuSim {
  float a[3] = {0.98f, 0.0f, 0.15f}, g[3] = {0, 0, 0}; int reads = 0;
  bool update() { reads++; return true; }
  void getAccel(float* x, float* y, float* z) { *x = a[0]; *y = a[1]; *z = a[2]; }
  void getGyro(float* x, float* y, float* z) { *x = g[0]; *y = g[1]; *z = g[2]; }
};
struct PowerSim { int level = 87; int offs = 0; int getBatteryLevel() { return level; } void powerOff() { offs++; } };
struct M5Config {};

struct M5Sim {
  DisplaySim Display; ButtonSim BtnA, BtnB; SpeakerSim Speaker; PowerSim Power; ImuSim Imu;
  M5Config config() { return {}; }
  void begin(const M5Config&) {}
  void update() { BtnA.tick(); BtnB.tick(); }
};
inline M5Sim M5;
