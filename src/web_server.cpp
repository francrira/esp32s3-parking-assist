#include "web_server.h"
#include <WiFi.h>
#include <WebServer.h>

#include "config_wifi.h"
#include "web_page.h"   


static WebServer server(80);
static AppState* gState = nullptr;

static const char* zoneToStr(DistZone z) {
  switch (z) {
    case Z_SAFE:  return "SAFE";
    case Z_10_5:  return "WARN_10_5";
    case Z_5_3:   return "DANGER_5_3";
    case Z_LE_3:  return "CRITICAL_LE_3";
    default:      return "INVALID";
  }
}

static String jsonStatus() {
  String out;
  out.reserve(256);
  out += "{";

  out += "\"dist_cm\":";
  if (isnan(gState->distCm)) out += "null";
  else out += String(gState->distCm, 1);

  out += ",\"zone\":\"";
  out += zoneToStr(gState->zone);
  out += "\"";

  out += ",\"temp_c\":";
  if (isnan(gState->dhtT)) out += "null";
  else out += String(gState->dhtT, 1);

  out += ",\"hum_pct\":";
  if (isnan(gState->dhtH)) out += "null";
  else out += String(gState->dhtH, 0);

  out += ",\"joy_x\":";
  out += String(gState->joyX);
  out += ",\"joy_y\":";
  out += String(gState->joyY);
  out += ",\"joy_btn\":";
  out += (gState->joyPressed ? "true" : "false");

  out += ",\"beep_on\":";
  out += (gState->beepOn ? "true" : "false");

  out += ",\"b37_addr\":";
  if (gState->b37Addr) {
    out += "\"0x";
    char buf[5];
    snprintf(buf, sizeof(buf), "%02X", gState->b37Addr);
    out += buf;
    out += "\"";
  } else {
    out += "null";
  }
  out += ",\"room_light\":";
  out += (gState->roomDark ? "\"DARK\"" : "\"BRIGHT\"");

  out += ",\"eco2_ppm\":";
  if (gState->ccsOk) out += String(gState->eco2Ppm); else out += "null";
  out += ",\"tvoc_ppb\":";
  if (gState->ccsOk) out += String(gState->tvocPpb); else out += "null";
  out += "}";
  return out;
}

static void handleRoot() {
  server.send(200, "text/html; charset=utf-8", web_index_html());
}

static void handleStatus() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", jsonStatus());
}

static void startSTAOrAP() {
  // ---------- Try STA first ----------
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("WiFi STA connecting to '%s' ...\n", WIFI_SSID);

  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 12000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());
    return;
  }

  // ---------- Fallback: AP mode ----------
  Serial.println("STA failed. Starting AP mode...");
  WiFi.mode(WIFI_AP);

  // This form is the most compatible across Arduino-ESP32 variants:
  // If you want open AP (no password), use: WiFi.softAP(AP_SSID);
  bool ok = false;
  if (AP_PASS && AP_PASS[0] != '\0') {
    ok = WiFi.softAP(AP_SSID, AP_PASS, 1, 0, 4); // explicit signature
  } else {
    ok = WiFi.softAP(AP_SSID);
  }

  Serial.print("AP start: ");
  Serial.println(ok ? "OK" : "FAILED");

  Serial.print("AP SSID: ");
  Serial.println(AP_SSID);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
  
Serial.printf("WEB: mode=%d\n", (int)WiFi.getMode());
Serial.print("WEB: IP=");
Serial.println(WiFi.getMode() == WIFI_AP ? WiFi.softAPIP() : WiFi.localIP());

}

void web_setup(AppState& s) {
  gState = &s;

  startSTAOrAP();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);

  server.begin();
  Serial.println("HTTP server started on port 80.");
}

void web_update(uint32_t now) {
  (void)now;
  server.handleClient();
}