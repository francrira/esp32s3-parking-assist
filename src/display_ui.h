#pragma once
#include <Arduino.h>
#include "app_state.h"
#include "config_pins.h"   // provides I2C_SDA, I2C_SCL, OLED_ADDR

void display_setup();
void display_render(const AppState& s, uint32_t now);
