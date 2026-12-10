#pragma once
#include <Arduino.h>

// ====== ESP32-S3 PIN MAP ======
static constexpr int PIN_DHT      = 4;

static constexpr int PIN_TRIG     = 5;
static constexpr int PIN_ECHO     = 18;   // ECHO via LLC -> GPIO18

static constexpr int PIN_JOY_X    = 1;    // ADC
static constexpr int PIN_JOY_Y    = 2;    // ADC
static constexpr int PIN_JOY_BUT  = 11;   // INPUT_PULLUP

static constexpr int PIN_MIC_AOUT = 3;    // ADC AOUT

static constexpr int PIN_BUZZER   = 12;   // B27
static constexpr int PIN_SPEAKER  = 13;   // B26

static constexpr int I2C_SDA      = 8;
static constexpr int I2C_SCL      = 9;

static constexpr int PIN_B30_OUT = 6;  // choose 6 or 15

// ====== I2C devices ======
static constexpr uint8_t OLED_ADDR = 0x3C;  // change to 0x3D if needed

// ====== Speaker PWM ======
static constexpr int SPEAKER_CH  = 0;
static constexpr int SPEAKER_RES = 10;
