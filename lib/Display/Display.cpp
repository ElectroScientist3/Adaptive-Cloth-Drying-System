#include "Display.h"

#include <string.h>

namespace {

// ST7735 is 128 x 160 in portrait mode.
constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 160;

// Custom colors
constexpr uint16_t BG       = 0x0000; // black
constexpr uint16_t WHITE    = 0xFFFF;
constexpr uint16_t BLUE     = 0x03BF;
constexpr uint16_t CYAN     = 0x05FF;
constexpr uint16_t GREEN    = 0x07E0;
constexpr uint16_t RED      = 0xF800;
constexpr uint16_t YELLOW   = 0xFFE0;
constexpr uint16_t ORANGE   = 0xFD20;
constexpr uint16_t DARKGREY = 0x4208;
constexpr uint16_t PANEL    = 0x0841;

// ---------- Small icons ----------

void drawFanIcon(Adafruit_ST7735& tft, int x, int y, uint16_t color) {
  tft.drawCircle(x + 8, y + 8, 2, color);
  tft.fillCircle(x + 8, y + 3, 3, color);
  tft.fillCircle(x + 13, y + 8, 3, color);
  tft.fillCircle(x + 8, y + 13, 3, color);
  tft.fillCircle(x + 3, y + 8, 3, color);
}

void drawRainIcon(Adafruit_ST7735& tft, int x, int y) {
  tft.fillCircle(x + 8,  y + 9,  5, WHITE);
  tft.fillCircle(x + 15, y + 6,  7, WHITE);
  tft.fillCircle(x + 23, y + 9,  5, WHITE);
  tft.fillRoundRect(x + 6, y + 9, 20, 7, 3, WHITE);

  tft.drawLine(x + 8,  y + 19, x + 5,  y + 24, CYAN);
  tft.drawLine(x + 16, y + 19, x + 13, y + 24, CYAN);
  tft.drawLine(x + 24, y + 19, x + 21, y + 24, CYAN);
}

void drawSunIcon(Adafruit_ST7735& tft, int x, int y) {
  tft.fillCircle(x + 10, y + 10, 6, YELLOW);
  tft.drawLine(x + 10, y,      x + 10, y + 3, YELLOW);
  tft.drawLine(x + 10, y + 17, x + 10, y + 20, YELLOW);
  tft.drawLine(x,      y + 10, x + 3, y + 10, YELLOW);
  tft.drawLine(x + 17, y + 10, x + 20, y + 10, YELLOW);
}

void drawRackIcon(Adafruit_ST7735& tft, int x, int y, bool outdoor) {
  const uint16_t color = outdoor ? YELLOW : CYAN;
  tft.drawLine(x + 2,  y + 3,  x + 22, y + 3,  color);
  tft.drawLine(x + 3,  y + 3,  x + 3,  y + 17, color);
  tft.drawLine(x + 21, y + 3,  x + 21, y + 17, color);
  tft.drawLine(x + 0,  y + 18, x + 24, y + 18, color);
  tft.fillRect(x + 8, y + 5, 9, 11, outdoor ? CYAN : DARKGREY);
  tft.drawRect(x + 8, y + 5, 9, 11, color);
}

// ---------- UI helpers ----------

void drawPanel(Adafruit_ST7735& tft, int x, int y, int w, int h, uint16_t border = BLUE) {
  tft.fillRoundRect(x, y, w, h, 4, PANEL);
  tft.drawRoundRect(x, y, w, h, 4, border);
}

void printClipped(Adafruit_ST7735& tft, const char* text, int x, int y, int maxChars) {
  if (!text) return;
  for (int i = 0; i < maxChars && text[i] != '\0'; ++i) {
    tft.print(text[i]);
  }
}

// Static initialization tracking for renderMainScreen
bool g_mainScreenInitialized = false;

void resetDisplayInitialization() {
  g_mainScreenInitialized = false;
}

} // namespace

Display::Display(uint8_t cs, uint8_t dc, uint8_t rst) : tft_(cs, dc, rst) {}

void Display::begin() {
  tft_.initR(INITR_BLACKTAB);
  tft_.setRotation(0);
  tft_.fillScreen(BG);
  tft_.setTextWrap(false);
}

void Display::clear() {
  tft_.fillScreen(BG);
}

void Display::renderMainScreen(float weightKg, float tempC, float humidity,
                               bool rain, bool rackOutdoor,
                               uint8_t fanSpeed, bool bluetoothConnected,
                               const char* state, const char* warningMessage,
                               float dryingProgress, bool limitSwitchTriggered) {
  // Clamp limits safely
  if (dryingProgress < 0.0f) dryingProgress = 0.0f;
  if (dryingProgress > 1.0f) dryingProgress = 1.0f;
  if (fanSpeed > 100) fanSpeed = 100;

  // 1. Draw static UI elements ONCE. This stops screen flickering.
  if (!g_mainScreenInitialized) {
    tft_.fillScreen(BG);

    // Top Header Bar
    tft_.fillRect(0, 0, SCREEN_W, 14, 0x0208);

    // Draw all panel outlines. Clean grid layout.
    drawPanel(tft_, 4,  18, 58, 40, CYAN);   // Weight Panel
    drawPanel(tft_, 66, 18, 58, 40, ORANGE); // Temp Panel
    drawPanel(tft_, 4,  62, 58, 30, CYAN);   // Hum Panel
    drawPanel(tft_, 66, 62, 58, 30, GREEN);  // Fan Panel
    drawPanel(tft_, 4,  96, 58, 30, WHITE);  // Weather Panel
    drawPanel(tft_, 66, 96, 58, 30, YELLOW); // Rack Panel
    drawPanel(tft_, 4,  130, 120, 16, BLUE); // Progress Panel

    // Static text labels
    tft_.setTextSize(1);
    tft_.setTextColor(WHITE, PANEL);
    tft_.setCursor(10, 22);  tft_.print("WEIGHT kg");
    tft_.setCursor(72, 22);  tft_.print("TEMP C");
    tft_.setCursor(10, 66);  tft_.print("HUMIDITY");
    tft_.setCursor(72, 66);  tft_.print("FAN SPD");
    tft_.setCursor(10, 134); tft_.print("NDry ");

    g_mainScreenInitialized = true;
  }

  // 2. Dynamic Header Updates
  tft_.setTextSize(1);
  tft_.setTextColor(WHITE, 0x0208);
  tft_.setCursor(4, 3);
  tft_.print("12:30"); // Replace with actual time var if available
  
  tft_.setTextColor(bluetoothConnected ? CYAN : DARKGREY, 0x0208);
  tft_.setCursor(110, 3);
  tft_.print(bluetoothConnected ? "BT" : "--");

  // 3. Weight & Temp Values (Large Text)
  tft_.setTextSize(2);
  tft_.setTextColor(WHITE, PANEL);
  tft_.setCursor(10, 36);
  tft_.print(weightKg, 2);
  tft_.print(" "); // Pad space to clear previous ghost characters

  tft_.setTextColor(ORANGE, PANEL);
  tft_.setCursor(72, 36);
  tft_.print(tempC, 1);
  tft_.print(" "); 

  // 4. Humidity & Fan Values (Small Text)
  tft_.setTextSize(1);
  tft_.setTextColor(CYAN, PANEL);
  tft_.setCursor(10, 78);
  tft_.print(humidity, 0);
  tft_.print("%  ");

  tft_.setTextColor(GREEN, PANEL);
  tft_.setCursor(72, 78);
  tft_.print(fanSpeed);
  tft_.print("%  ");

  // 5. Weather & Rack Icons (Clear inner panel bounds before drawing)
  tft_.fillRoundRect(6, 98, 54, 26, 2, PANEL); 
  if (rain) {
    drawRainIcon(tft_, 10, 100);
    tft_.setTextColor(CYAN, PANEL);
    tft_.setCursor(34, 108); tft_.print("RAIN");
  } else {
    drawSunIcon(tft_, 10, 100);
    tft_.setTextColor(YELLOW, PANEL);
    tft_.setCursor(34, 108); tft_.print("SUN");
  }

  tft_.fillRoundRect(68, 98, 54, 26, 2, PANEL);
  drawRackIcon(tft_, 72, 102, rackOutdoor);
  tft_.setTextColor(rackOutdoor ? YELLOW : CYAN, PANEL);
  tft_.setCursor(98, 108);
  tft_.print(rackOutdoor ? "OUT" : "IN ");

  // 6. Progress Bar
  const int barW = 70;
  const int barX = 40;
  const int barY = 134;
  const int fillW = static_cast<int>(barW * dryingProgress);
  const bool isDrying = state &&
                        (strcmp(state, "Drying") == 0 ||
                         strcmp(state, "Monitoring") == 0);
  tft_.fillRect(4, 130, 34, 14, PANEL);
  tft_.setTextColor(isDrying ? GREEN : DARKGREY, PANEL);
  tft_.setCursor(4, 134);
  tft_.print(isDrying ? "Drying" : "NDry ");
  tft_.fillRect(barX, barY, barW, 8, DARKGREY);
  if (fillW > 0) {
    tft_.fillRect(barX, barY, fillW, 8, GREEN);
  }

  // 7. Footer Status / Warning Area
  tft_.setTextSize(1);
  if (warningMessage && warningMessage[0] != '\0') {
    tft_.fillRect(0, 148, SCREEN_W, 12, RED);
    tft_.setTextColor(WHITE, RED);
    tft_.setCursor(4, 150);
    printClipped(tft_, warningMessage, 4, 150, 16);
    tft_.setCursor(80, 150);
    tft_.print("LIM:");
    if (limitSwitchTriggered) {
      tft_.setTextColor(BLUE, RED);
      tft_.print("LOW");
    } else {
      tft_.setTextColor(GREEN, RED);
      tft_.print("HIGH");
    }
  } else {
    tft_.fillRect(0, 148, SCREEN_W, 12, BG);
    tft_.setTextColor(GREEN, BG);
    tft_.setCursor(4, 150);
    tft_.print(state ? state : "System OK");
    tft_.setCursor(80, 150);
    tft_.print("LIM:");
    if (limitSwitchTriggered) {
      tft_.setTextColor(BLUE, BG);
      tft_.print("LOW");
    } else {
      tft_.setTextColor(GREEN, BG);
      tft_.print("HIGH");
    }
  }
}

void Display::renderMenu(const char* title, const char* item1,
                         const char* item2, const char* item3,
                         int selectedIndex) {
  tft_.fillScreen(BG);

  tft_.fillRect(0, 0, SCREEN_W, 20, BLUE);
  tft_.setTextSize(1);
  tft_.setTextColor(WHITE, BLUE);
  tft_.setCursor(6, 6);
  printClipped(tft_, title ? title : "MENU", 6, 6, 18);

  const char* items[3] = {item1, item2, item3};

  for (int i = 0; i < 3; ++i) {
    if (!items[i]) {
      continue;
    }

    const int y = 30 + i * 32;
    const bool selected = (i == selectedIndex);

    if (selected) {
      tft_.fillRoundRect(4, y, 120, 24, 4, GREEN);
      tft_.setTextColor(BG, GREEN);
    } else {
      tft_.fillRoundRect(4, y, 120, 24, 4, PANEL);
      tft_.drawRoundRect(4, y, 120, 24, 4, BLUE);
      tft_.setTextColor(WHITE, PANEL);
    }

    tft_.setCursor(10, y + 8);
    printClipped(tft_, items[i], 10, y + 8, 18);
  }

  tft_.setTextColor(DARKGREY, BG);
  tft_.setCursor(5, 133);
  tft_.print("UP/DOWN: SELECT");

  tft_.setCursor(5, 145);
  tft_.print("BUTTON: ENTER");
}

void Display::resetInitialization() {
  ::resetDisplayInitialization();
}