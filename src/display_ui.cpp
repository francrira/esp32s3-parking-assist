#include "display_ui.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <config_pins.h>


static constexpr uint32_t OLED_PERIOD_MS = 120;

static Adafruit_SSD1306 display(128, 64, &Wire, -1);

static const char* zoneName(DistZone z) {
  switch (z) {
    case Z_SAFE:  return "SAFE >10";
    case Z_10_5:  return "10..5";
    case Z_5_3:   return "5..3";
    case Z_LE_3:  return "<=3";
    default:      return "INVALID";
  }
}

static void drawHeader(const char* title) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(title);
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
}

static void pageDht(const AppState& s) {
  drawHeader("DHT11 Temp/Humidity");
  display.setTextSize(2);
  display.setCursor(0, 16);
  if (isnan(s.dhtT) || isnan(s.dhtH)) {
    display.println("No data");
  } else {
    display.printf("T %.1fC\n", s.dhtT);
    display.printf("H %.0f%%", s.dhtH);
  }
  display.setTextSize(1);
  display.setCursor(0, 48);
  if (s.ccsOk) display.printf("eCO2 %u ppm", (unsigned)s.eco2Ppm);
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Joy press -> next");
  display.display();
}

static void pageDistance(const AppState& s) {
  drawHeader("Distance + B37");
  display.setTextSize(2);
  display.setCursor(0, 16);
  if (isnan(s.distCm)) display.println("No echo");
  else display.printf("%.1f cm", s.distCm);

  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print("Zone: ");
  display.println(zoneName(s.zone));

  display.setCursor(0, 50);
  display.print("B37: ");
  if (s.b37Addr) display.printf("0x%02X", s.b37Addr);
  else display.print("not found");

  display.setCursor(0, 56);
  display.print("Joy press -> next");
  display.display();
}

static void pageJoystick(const AppState& s) {
  drawHeader("Joystick");
  display.setTextSize(1);
  display.setCursor(0, 16);
  display.printf("X: %4d\n", s.joyX);
  display.printf("Y: %4d\n", s.joyY);
  display.printf("BUT: %s\n", s.joyPressed ? "PRESSED" : "RELEASED");
  display.setCursor(0, 56);
  display.print("Joy press -> next");
  display.display();
}

static void pageMic(const AppState& s) {
  drawHeader("Mic Noise History");
  display.setTextSize(1);
  display.setCursor(0, 12);
  display.printf("P2P:%u F:%u L:%u", (unsigned)s.micLatestP2P,
                 (unsigned)s.micFloor, (unsigned)s.micLevel);

  // Graph area
  const int x0 = 0, y0 = 28, w = 128, h = 36;
  display.drawRect(x0, y0, w, h, SSD1306_WHITE);

  for (int i = 0; i < AppState::MIC_HIST_N; i++) {
    int idx = (s.micHistIdx + i) % AppState::MIC_HIST_N;
    uint16_t v = s.micHist[idx];

    float vn = (v > 800) ? 800.0f : (float)v;
    int bar = (int)((vn / 800.0f) * (h - 2));
    if (bar < 0) bar = 0;
    if (bar > (h - 2)) bar = h - 2;

    int x = x0 + (i * 2);
    int y = (y0 + h - 2) - bar;

    display.drawLine(x, y0 + h - 2, x, y, SSD1306_WHITE);
    if (x + 1 < x0 + w) display.drawLine(x + 1, y0 + h - 2, x + 1, y, SSD1306_WHITE);
  }

  display.setCursor(0, 56);
  display.print("Joy press -> next");
  display.display();
}

void display_setup() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    // If OLED fails, halt (better than silent failure)
    Serial.println("OLED: SSD1306 init FAILED (check wiring / address 0x3C/0x3D)");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.display();
}

void display_render(const AppState& s, uint32_t now) {
  // throttle refresh
  static uint32_t last = 0;
  if (now - last < OLED_PERIOD_MS) return;
  last = now;

  switch (s.page) {
    case PAGE_DHT:         pageDht(s); break;
    case PAGE_DISTANCE:    pageDistance(s); break;
    case PAGE_JOYSTICK:    pageJoystick(s); break;
    case PAGE_MIC_HISTORY: pageMic(s); break;
    default:               pageDht(s); break;
  }
}
