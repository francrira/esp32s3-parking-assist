#include "sensors.h"
#include "config_pins.h"
#include <DHT.h>
#include <Adafruit_CCS811.h>

// ---- Timing constants ----
static constexpr uint32_t DEBOUNCE_MS   = 60;
static constexpr uint32_t DHT_PERIOD_MS = 2500;
static constexpr uint32_t DIST_PERIOD_MS= 80;
static constexpr uint32_t JOY_PERIOD_MS = 100;
static constexpr uint32_t MIC_PERIOD_MS = 180;
static constexpr uint32_t B30_PERIOD_MS = 100;
static constexpr uint32_t CCS_PERIOD_MS = 1000;

static uint16_t readAdcAvg(int pin, int n = 16) {
  uint32_t sum = 0;
  for (int i = 0; i < n; i++) {
    sum += (uint16_t)analogRead(pin);
    delayMicroseconds(200);
  }
  return (uint16_t)(sum / (uint32_t)n);
}
// Mic baseline behavior
static constexpr uint16_t FLOOR_RISE_DIV = 400;  // bigger = slower upward drift tracking

static DHT dht(PIN_DHT, DHT11);
static Adafruit_CCS811 ccs;

static inline uint16_t median3(uint16_t a, uint16_t b, uint16_t c) {
  return max(min(a, b), min(max(a, b), c));
}

static float readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000);
  if (us == 0) return NAN;
  return (us * 0.0343f) / 2.0f;
}

static uint16_t readMicPeakToPeak(uint16_t samples = 120) {
  int minV = 4095, maxV = 0;
  for (uint16_t i = 0; i < samples; i++) {
    int v = analogRead(PIN_MIC_AOUT);
    if (v < minV) minV = v;
    if (v > maxV) maxV = v;
    delayMicroseconds(200);
  }
  return (uint16_t)(maxV - minV);
}

static DistZone getZone(float cm) {
  if (isnan(cm)) return Z_INVALID;
  if (cm > 10.0f) return Z_SAFE;
  if (cm > 5.0f)  return Z_10_5;
  if (cm > 3.0f)  return Z_5_3;
  return Z_LE_3;
}

void sensors_setup(AppState& s) {
  // ADC stability on ESP32
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  pinMode(PIN_B30_OUT, INPUT);

  pinMode(PIN_JOY_BUT, INPUT_PULLUP);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  dht.begin();

  // CCS811 is optional: if it is missing, log it and keep the rest of the system running.
  s.ccsOk = ccs.begin();
  Serial.println(s.ccsOk ? "CCS811: OK"
                         : "CCS811: not found (check VIN/GND/SDA/SCL, WAKE->GND, address 0x5A/0x5B)");
}

static void nextPage(AppState& s) {
  s.page = static_cast<Page>((static_cast<uint8_t>(s.page) + 1) % PAGE_COUNT);
}

void update_joystick(AppState& s, uint32_t now) {
  // Debounce joystick button for page switching
  bool jbNow = digitalRead(PIN_JOY_BUT);
  if (jbNow != s.lastJoyBtnRead) {
    s.lastJoyBtnRead = jbNow;
    s.lastJoyBtnChangeMs = now;
  }
  if ((now - s.lastJoyBtnChangeMs) > DEBOUNCE_MS) {
    if (jbNow != s.lastJoyBtnStable) {
      s.lastJoyBtnStable = jbNow;
      if (s.lastJoyBtnStable == LOW) nextPage(s);
    }
  }

  if (now - s.lastJoyMs >= JOY_PERIOD_MS) {
    s.lastJoyMs = now;
    s.joyX = analogRead(PIN_JOY_X);
    s.joyY = analogRead(PIN_JOY_Y);
    s.joyPressed = (digitalRead(PIN_JOY_BUT) == LOW);
  }
}

void update_dht(AppState& s, uint32_t now) {
  if (now - s.lastDhtMs >= DHT_PERIOD_MS) {
    s.lastDhtMs = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {
      s.dhtH = h;
      s.dhtT = t;
    }
  }
}

void update_distance(AppState& s, uint32_t now) {
  if (now - s.lastDistMs >= DIST_PERIOD_MS) {
    s.lastDistMs = now;
    s.distCm = readDistanceCm();
    s.zone = getZone(s.distCm);
  }
}

void update_microphone(AppState& s, uint32_t now) {
  if (now - s.lastMicMs >= MIC_PERIOD_MS) {
    s.lastMicMs = now;

    // Median-of-3 P2P reads for stability
    uint16_t p1 = readMicPeakToPeak(90);
    uint16_t p2 = readMicPeakToPeak(90);
    uint16_t p3 = readMicPeakToPeak(90);
    s.micLatestP2P = median3(p1, p2, p3);

    // ---- Baseline = MIN of last 20 P2P samples (auto "reset") ----
    // ----- Window-min baseline (auto "reset") -----
    s.micP2PWin[s.micP2PWinIdx] = s.micLatestP2P;
    s.micP2PWinIdx = (s.micP2PWinIdx + 1) % AppState::MIC_BASE_N;
    if (s.micP2PWinCount < AppState::MIC_BASE_N) s.micP2PWinCount++;

    uint16_t minP = 65535;
    for (int i = 0; i < s.micP2PWinCount; i++) {
      if (s.micP2PWin[i] < minP) minP = s.micP2PWin[i];
    }
    s.micFloor = (minP == 65535) ? s.micLatestP2P : minP;

    s.micLevel = (s.micLatestP2P > s.micFloor) ? (s.micLatestP2P - s.micFloor) : 0;

    // Save micLevel to history
    s.micHist[s.micHistIdx] = s.micLevel;
    s.micHistIdx = (s.micHistIdx + 1) % AppState::MIC_HIST_N;

    // ----- Trigger rule (your requirement) -----
    // When speaker / loud events make P2P around 1200 -> trigger buzzer.
    static constexpr uint16_t BUZZ_P2P_TH = 1200;
    // Extra relative condition improves robustness if baseline shifts:
    static constexpr uint16_t BUZZ_ABOVE_FLOOR = 800; // tune 600..1000

    s.micTrigger = (s.micLatestP2P >= BUZZ_P2P_TH) ||
                   (s.micLatestP2P >= (uint16_t)(s.micFloor + BUZZ_ABOVE_FLOOR));
  }
}

void update_room_light_b30(AppState& s, uint32_t now) {
  if (now - s.lastB30Ms < B30_PERIOD_MS) return;
  s.lastB30Ms = now;

  bool v = digitalRead(PIN_B30_OUT);   // might be inverted
  // Stabilize: require 5 consecutive reads before changing mode
  if (v == s.b30Last) {
    if (s.b30StableCnt < 5) s.b30StableCnt++;
  } else {
    s.b30StableCnt = 0;
    s.b30Last = v;
  }

  if (s.b30StableCnt >= 5) {
    // If inverted, flip the assignment below
    s.roomDark = (v == LOW);
  }
}

void update_air_quality(AppState& s, uint32_t now) {
  if (!s.ccsOk || now - s.lastCcsMs < CCS_PERIOD_MS) return;
  s.lastCcsMs = now;
  if (!ccs.available()) return;

  // Compensate with the DHT11 readings when they are valid
  if (!isnan(s.dhtH) && !isnan(s.dhtT)) ccs.setEnvironmentalData(s.dhtH, s.dhtT);

  if (ccs.readData() == 0) {  // 0 = success in the Adafruit library
    s.eco2Ppm = ccs.geteCO2();
    s.tvocPpb = ccs.getTVOC();
  }
}

void sensors_update(AppState& s, uint32_t now) {
  update_joystick(s, now);
  update_dht(s, now);
  update_distance(s, now);
  update_microphone(s, now);
  update_room_light_b30(s, now);
  update_air_quality(s, now);
}
