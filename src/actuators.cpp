#include "actuators.h"
#include "config_pins.h"
#include <Wire.h>

// ======== B37 “color simulation” masks (NOT real colors) ========
static constexpr uint8_t MASK_GREEN  = 0b00000011; // LEDs 0-1
static constexpr uint8_t MASK_ORANGE = 0b00001100; // LEDs 2-3
static constexpr uint8_t MASK_YELLOW = 0b00110000; // LEDs 4-5
static constexpr uint8_t MASK_RED    = 0b11000000; // LEDs 6-7

// ======== Buzzer pulse time ========
static constexpr uint32_t BUZZ_ON_MS  = 250;

// ======== Speaker beeper thresholds (10/5/3 cm) ========
static uint16_t distanceToBeepPeriodMs(float cm) {
  if (isnan(cm)) return 0xFFFF;
  if (cm > 10.0f) return 0xFFFF;
  if (cm > 5.0f)  return 800;
  if (cm > 3.0f)  return 250;
  return 120;
}

static uint16_t distanceZoneToneHz(float cm) {
  if (isnan(cm)) return 0;
  if (cm <= 3.0f) return 2400;
  if (cm <= 5.0f) return 1800;
  if (cm <= 10.0f) return 1200;
  return 0;
}

// ======== I2C helper ========
static bool i2cPing(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

static uint8_t detectB37Address() {
  const uint8_t candidates[] = {
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,
    0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F
  };
  for (uint8_t a : candidates) {
    if (a == OLED_ADDR) continue;
    if (i2cPing(a)) return a;
  }
  return 0;
}

static void b37WriteRaw(uint8_t addr, uint8_t value) {
  if (!addr) return;
  Wire.beginTransmission(addr);
  Wire.write(value);
  Wire.endTransmission();
}

static void b37WriteMask(AppState& s, uint8_t mask) {
  if (!s.b37Addr) return;
  uint8_t out = s.b37ActiveLow ? (uint8_t)~mask : mask;
  b37WriteRaw(s.b37Addr, out);
}

static void updateB37(AppState& s, uint32_t now) {
  if (!s.b37Addr) return;

  uint8_t mask = 0;
  uint16_t blinkMs = 0;

  switch (s.zone) {
    case Z_SAFE:  mask = MASK_GREEN;  blinkMs = 0;   break;
    case Z_10_5:  mask = MASK_ORANGE; blinkMs = 800; break;
    case Z_5_3:   mask = MASK_YELLOW; blinkMs = 300; break;
    case Z_LE_3:  mask = MASK_RED;    blinkMs = 120; break;
    case Z_INVALID:
    default:      mask = 0;           blinkMs = 0;   break;
  }

  if (blinkMs == 0) {
    s.ledBlinkState = true;
    b37WriteMask(s, mask);
    s.nextLedToggleMs = now + 50;
    return;
  }

  if ((int32_t)(now - s.nextLedToggleMs) >= 0) {
    s.nextLedToggleMs = now + (blinkMs / 2);
    s.ledBlinkState = !s.ledBlinkState;
    b37WriteMask(s, s.ledBlinkState ? mask : 0);
  }
}

static void updateSpeaker(AppState& s, uint32_t now) {
  uint16_t period = distanceToBeepPeriodMs(s.distCm);
  uint16_t toneHz = distanceZoneToneHz(s.distCm);

  if (period == 0xFFFF) {
    s.beepOn = false;
    ledcWriteTone(SPEAKER_CH, 0);
    s.nextBeepToggleMs = now + 100;
    return;
  }

  if ((int32_t)(now - s.nextBeepToggleMs) >= 0) {
    s.nextBeepToggleMs = now + (period / 2);
    s.beepOn = !s.beepOn;
    ledcWriteTone(SPEAKER_CH, s.beepOn ? (toneHz ? toneHz : 1200) : 0);
  }
}

static void updateBuzzer(AppState& s, uint32_t now) {
  // Important: micTrigger must be produced by sensors.cpp
  if (s.micTrigger) {
    s.buzzUntilMs = now + BUZZ_ON_MS; // pulse extension
  }
  digitalWrite(PIN_BUZZER, (now < s.buzzUntilMs) ? HIGH : LOW);
}

void actuators_setup(AppState& s) {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  s.b37Addr = detectB37Address();
  if (s.b37Addr) b37WriteMask(s, 0);

  ledcSetup(SPEAKER_CH, 2000, SPEAKER_RES);
  ledcAttachPin(PIN_SPEAKER, SPEAKER_CH);
  ledcWriteTone(SPEAKER_CH, 0);
}

void actuators_update(AppState& s, uint32_t now) {
  updateSpeaker(s, now);
  updateBuzzer(s, now);
  updateB37(s, now);
}
