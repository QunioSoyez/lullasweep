#include "net.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>

#include <vector>

namespace {

constexpr const char* AP_NAME = "LullaSweep-Setup";
constexpr const char* TZ_NY = "EST5EDT,M3.2.0,M11.1.0";  // America/New_York
constexpr uint32_t PORTAL_AFTER_MS = 20000;  // saved network not up after this -> open portal
constexpr uint32_t RETRY_MS = 60000;         // retry the saved network this often

WiFiManager wm;
bool timeStarted = false;
bool wasConnected = false;
uint32_t downSinceMs = 0;
uint32_t lastRetryMs = 0;
bool portalWasActive = false;

void openPortal() {
  Serial.println("Wi-Fi: opening setup portal " + String(AP_NAME));
  wm.startConfigPortal(AP_NAME);  // non-blocking: returns right away, served by process()
  lastRetryMs = millis();
}

}  // namespace

void netBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  wm.setDebugOutput(false);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);  // stays open until Wi-Fi works
  std::vector<const char*> menu = {"wifi", "exit"};
  wm.setMenu(menu);
  wm.setTitle("LullaSweep");

  downSinceMs = millis();
  if (wm.getWiFiIsSaved()) {
    Serial.println("Wi-Fi: connecting to saved network");
    WiFi.begin();  // saved credentials, non-blocking
  } else {
    openPortal();  // first boot
  }
}

void netLoop() {
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;

  if (wm.getConfigPortalActive()) wm.process();
  const bool portalActive = wm.getConfigPortalActive();
  // Portal closed without Wi-Fi (someone tapped Exit): wait the full delay before reopening.
  if (portalWasActive && !portalActive && !connected) downSinceMs = now;
  portalWasActive = portalActive;

  if (connected) {
    if (!wasConnected) {
      Serial.printf("Wi-Fi: connected to %s, IP %s\n", WiFi.SSID().c_str(),
                    WiFi.localIP().toString().c_str());
      wasConnected = true;
    }
    if (wm.getConfigPortalActive()) {
      wm.stopConfigPortal();
      WiFi.mode(WIFI_STA);
    }
    if (!timeStarted) {
      configTzTime(TZ_NY, "pool.ntp.org", "time.nist.gov");  // SNTP keeps re-syncing itself
      timeStarted = true;
    }
    downSinceMs = now;
    return;
  }

  if (wasConnected) {
    Serial.println("Wi-Fi: lost connection");
    wasConnected = false;
  }

  if (!wm.getConfigPortalActive()) {
    // Unsigned math throughout: safe across the millis() rollover.
    if (now - downSinceMs >= PORTAL_AFTER_MS) openPortal();
    return;
  }

  // Portal open: keep trying the saved network, unless a phone is using the portal
  // (a connect attempt changes channel and would knock the phone off).
  if (wm.getWiFiIsSaved() && now - lastRetryMs >= RETRY_MS && WiFi.softAPgetStationNum() == 0) {
    Serial.println("Wi-Fi: retrying saved network");
    WiFi.begin();
    lastRetryMs = now;
  }
}

bool netTime(int& hour24, int& minute) {
  if (!timeStarted) return false;
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;  // 0 = don't wait
  if (t.tm_year + 1900 < 2025) return false;
  hour24 = t.tm_hour;
  minute = t.tm_min;
  return true;
}
