#pragma once

// ======================= WIFI CONFIG (TEMPLATE) =======================
// Copy this file to config_wifi.h and fill in your own values.
// config_wifi.h is listed in .gitignore so real credentials never reach the repository.

// Station mode (connect to an existing Wi-Fi network)
static constexpr const char* WIFI_SSID = "your-wifi-name";
static constexpr const char* WIFI_PASS = "your-wifi-password";

// If STA fails, the board falls back to Access Point mode (creates its own Wi-Fi)
static constexpr const char* AP_SSID   = "ESP32S3-ParkingAssist";
static constexpr const char* AP_PASS   = "change-me-123"; // min 8 chars, or "" for an open AP
