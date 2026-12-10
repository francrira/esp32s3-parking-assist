#include <Arduino.h>
#include <Wire.h>
#include "app_state.h"
#include "sensors.h"
#include "actuators.h"
#include "display_ui.h"
#include "web_server.h"
#include "config_pins.h"

static AppState state;

// Bring-up helper: list every device that answers on the I2C bus.
static void i2cScan() {
  Serial.println("\nI2C scan:");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  found 0x%02X\n", addr);
      found++;
    }
  }
  if (!found) Serial.println("  none found");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nBOOT: starting firmware");

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  i2cScan();

  display_setup();
  sensors_setup(state);
  actuators_setup(state);
  web_setup(state);
  Serial.println("System ready (with Web UI).");
}

// Cooperative, non-blocking main loop: every module keeps its own period
// and returns immediately when it has nothing to do.
void loop() {
  uint32_t now = millis();

  sensors_update(state, now);
  actuators_update(state, now);
  display_render(state, now);
  web_update(now);
}
