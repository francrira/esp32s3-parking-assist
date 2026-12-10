#pragma once
#include <Arduino.h>
#include "app_state.h"

// Wi-Fi (station with access-point fallback) + HTTP server: "/" dashboard, "/api/status" JSON
void web_setup(AppState& s);
void web_update(uint32_t now);
