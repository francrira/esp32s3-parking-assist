#pragma once
#include <Arduino.h>

enum Page : uint8_t {
  PAGE_DHT = 0,
  PAGE_DISTANCE,
  PAGE_JOYSTICK,
  PAGE_MIC_HISTORY,
  PAGE_COUNT
};

enum DistZone : uint8_t { Z_SAFE, Z_10_5, Z_5_3, Z_LE_3, Z_INVALID };

struct AppState {
  // UI
  Page page = PAGE_DHT;

  // Debounce state for joystick button
  bool lastJoyBtnStable = HIGH;
  bool lastJoyBtnRead   = HIGH;
  uint32_t lastJoyBtnChangeMs = 0;

  // Timing stamps
  uint32_t lastOledMs = 0;
  uint32_t lastDhtMs  = 0;
  uint32_t lastDistMs = 0;
  uint32_t lastJoyMs  = 0;
  uint32_t lastMicMs  = 0;

  // Sensors
  float dhtT = NAN, dhtH = NAN;
  float distCm = NAN;
  DistZone zone = Z_INVALID;

  int joyX = 0, joyY = 0;
  bool joyPressed = false;

  // Microphone (raw + baseline + level)
  static constexpr int MIC_HIST_N = 64;
  uint16_t micHist[MIC_HIST_N] = {0};
  int micHistIdx = 0;

  uint16_t micLatestP2P = 0;
  uint16_t micFloor     = 0;
  uint16_t micLevel     = 0;

  // --- Mic auto-baseline window (like "reset every 20 samples") ---
  static constexpr int MIC_BASE_N = 20;
  uint16_t micP2PWin[MIC_BASE_N] = {0};
  int micP2PWinIdx = 0;
  int micP2PWinCount = 0;

  // Set by sensors.cpp when mic should trigger buzzer
  bool micTrigger = false;

  // Actuators
  // Speaker beeper
  uint32_t nextBeepToggleMs = 0;
  bool beepOn = false;

  // Buzzer pulse control (mic threshold)
  uint32_t buzzUntilMs = 0;

  // B37 (I2C LED board)
  uint8_t  b37Addr = 0;          // 0 => not detected
  bool     b37ActiveLow = true;  // if inverted, flip
  uint32_t nextLedToggleMs = 0;
  bool     ledBlinkState = false;
  
  // B04 photoresistor
  bool roomDark = false;
  uint32_t lastB30Ms = 0;
  uint8_t b30StableCnt = 0;
  bool b30Last = false;

  // CCS811 air-quality sensor (optional: firmware keeps running without it)
  bool     ccsOk = false;
  uint16_t eco2Ppm = 0;
  uint16_t tvocPpb = 0;
  uint32_t lastCcsMs = 0;

};
