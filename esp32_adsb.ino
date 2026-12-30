#include <memory>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "web_pages.h"

static const int LED_PIN = 2;
static const int BOOT_BTN_PIN = 0;
static const char* AP_SSID = "ESP32-ADSB-Setup";
static const char* MDNS_HOST = "esp32-adsb";
static const char* FW_VERSION = "1.2.0";

WebServer server(80);
DNSServer dnsServer;
Preferences prefs;

bool isApMode = false;
String connectedSsid = "";
String deviceIp = "192.168.4.1";
unsigned long bootBtnDownSince = 0;
unsigned long lastWifiCheckMs = 0;

// Small in-RAM LRU cache for hexdb.io airport JSON (avoids redundant TLS handshakes)
static const int APT_CACHE_SIZE = 24;
struct AptCacheEntry {
  String code;
  String json;
  unsigned long usedAt;
};
static AptCacheEntry g_aptCache[APT_CACHE_SIZE];

// Saved observer & UI defaults (editable & auto-saved in UI)
double obsLat = 51.4700;
double obsLon = -0.4543;
int obsRadiusNm = 80;
String obsName = "HOME BASE";
String uiView = "map";
String uiLayer = "dark";
double uiZoom = 9.0;
int uiOpacity = 40;
String uiFilter = "all";
bool uiAirports = true;

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    unsigned char c = (unsigned char)s[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c >= 0x20 && c <= 0x7E) out += (char)c;
    else out += ' ';
  }
  return out;
}

String sanitizeToken(String s, size_t maxLen = 16) {
  s.trim();
  String out;
  for (size_t i = 0; i < s.length() && out.length() < maxLen; i++) {
    char c = s[i];
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_') {
      out += c;
    }
  }
  return out;
}

static uint8_t g_streamBuf[2048];

// Streams an HTTPS JSON endpoint directly to the HTTP client in 2KB chunks
// using a static buffer + heap-allocated TLS client to keep loopTask stack tiny.
bool streamHttpsJsonToClient(const String& url, int timeoutMs = 10000) {
  std::unique_ptr<WiFiClientSecure> tls(new WiFiClientSecure());
  tls->setInsecure();
  tls->setTimeout(timeoutMs / 1000);

  HTTPClient http;
  http.useHTTP10(true);
  http.setConnectTimeout(timeoutMs);
  http.setTimeout(timeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("ESP32-ADSB-Tracker/1.0");

  if (!http.begin(*tls, url)) {
    return false;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    http.end();
    return false;
  }

  int contentLen = http.getSize();
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.setContentLength(contentLen > 0 ? contentLen : CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");

  WiFiClient* stream = http.getStreamPtr();
  WiFiClient client = server.client();
  int remaining = contentLen;
  unsigned long lastData = millis();

  while (http.connected() && client.connected() && (remaining > 0 || remaining == -1)) {
    size_t avail = stream->available();
    if (avail > 0) {
      size_t toRead = avail > sizeof(g_streamBuf) ? sizeof(g_streamBuf) : avail;
      int n = stream->readBytes(g_streamBuf, toRead);
      if (n > 0) {
        if (contentLen > 0) {
          client.write(g_streamBuf, n);
          remaining -= n;
        } else {
          String chunkHdr = String(n, HEX) + "\r\n";
          client.print(chunkHdr);
          client.write(g_streamBuf, n);
          client.print("\r\n");
        }
        lastData = millis();
      }
    } else {
      if (!stream->connected() && stream->available() == 0) break;
      if (millis() - lastData > (unsigned long)timeoutMs) break;
      delay(2);
    }
  }

  if (contentLen <= 0 && client.connected()) {
    client.print("0\r\n\r\n");
  }

  http.end();
  return true;
}

// Fetches a small JSON response (< 24KB) as a String for combining metadata
String fetchSmallHttpsJson(const String& url, int timeoutMs = 6000) {
  std::unique_ptr<WiFiClientSecure> tls(new WiFiClientSecure());
  tls->setInsecure();
  tls->setTimeout(timeoutMs / 1000);

  HTTPClient http;
  http.useHTTP10(true);
  http.setConnectTimeout(timeoutMs);
  http.setTimeout(timeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("ESP32-ADSB-Tracker/1.0");

  if (!http.begin(*tls, url)) return "";
  int code = http.GET();
  String payload = "";
  if (code == HTTP_CODE_OK) {
    int len = http.getSize();
    if (len < 24000) {
      payload = http.getString();
    }
  }
  http.end();
  payload.trim();
  if (payload.length() >= 2 && payload[0] == '{' && payload[payload.length() - 1] == '}') return payload;
  return "";
}

String getCachedAirportJson(const String& iataCode) {
  unsigned long now = millis();
  int freeIdx = -1;
  int oldestIdx = 0;
  unsigned long oldestTime = ULONG_MAX;
  for (int i = 0; i < APT_CACHE_SIZE; i++) {
    if (g_aptCache[i].code == iataCode && g_aptCache[i].json.length() > 0) {
      g_aptCache[i].usedAt = now;
      return g_aptCache[i].json;
    }
    if (g_aptCache[i].code.length() == 0 && freeIdx < 0) freeIdx = i;
    if (g_aptCache[i].usedAt < oldestTime) { oldestTime = g_aptCache[i].usedAt; oldestIdx = i; }
  }
  String raw = fetchSmallHttpsJson("https://hexdb.io/api/v1/airport/iata/" + iataCode, 3500);
  if (raw.length() > 0 && raw.length() < 1024) {
    int slot = (freeIdx >= 0) ? freeIdx : oldestIdx;
    g_aptCache[slot].code = iataCode;
    g_aptCache[slot].json = raw;
    g_aptCache[slot].usedAt = now;
  }
  return raw;
}

void loadObserverConfig() {
  prefs.begin("adsb_cfg", true);
  obsLat = prefs.getDouble("lat", 51.4700);
  obsLon = prefs.getDouble("lon", -0.4543);
  obsRadiusNm = prefs.getInt("rad", 80);
  obsName = prefs.getString("name", "HOME BASE");
  uiView = prefs.getString("view", "map");
  uiLayer = prefs.getString("layer", "dark");
  uiZoom = prefs.getDouble("zoom", 9.0);
  uiOpacity = prefs.getInt("opac", 40);
  uiFilter = prefs.getString("filt", "all");
  uiAirports = prefs.getBool("apts", true);
  prefs.end();
  if (obsRadiusNm < 2) obsRadiusNm = 2;
  if (obsRadiusNm > 250) obsRadiusNm = 250;
  if (uiZoom < 4.0) uiZoom = 4.0;
  if (uiZoom > 15.0) uiZoom = 15.0;
  if (uiOpacity < 0) uiOpacity = 0;
  if (uiOpacity > 100) uiOpacity = 100;
}

void saveObserverConfig() {
  prefs.begin("adsb_cfg", false);
  prefs.putDouble("lat", obsLat);
  prefs.putDouble("lon", obsLon);
  prefs.putInt("rad", obsRadiusNm);
  prefs.putString("name", obsName);
  prefs.putString("view", uiView);
  prefs.putString("layer", uiLayer);
  prefs.putDouble("zoom", uiZoom);
  prefs.putInt("opac", uiOpacity);
  prefs.putString("filt", uiFilter);
  prefs.putBool("apts", uiAirports);
  prefs.end();
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    if (isApMode) {
      server.sendHeader("Location", "/setup", true);
      server.send(302, "text/plain", "");
    } else {
      server.send_P(200, "text/html", ADSB_HTML);
    }
  });

  server.on("/tracker", HTTP_GET, []() {
    server.send_P(200, "text/html", ADSB_HTML);
  });

  server.on("/setup", HTTP_GET, []() {
    server.send_P(200, "text/html", SETUP_HTML);
  });

  // Device status & saved observer config
  server.on("/api/config", HTTP_GET, []() {
    String j = "{\"mode\":\"";
    j += isApMode ? "AP" : "STA";
    j += "\",\"ip\":\"";
    j += deviceIp;
    j += "\",\"ssid\":\"";
    j += jsonEscape(connectedSsid);
    j += "\",\"lat\":";
    j += String(obsLat, 5);
    j += ",\"lon\":";
    j += String(obsLon, 5);
    j += ",\"radius\":";
    j += String(obsRadiusNm);
    j += ",\"name\":\"";
    j += jsonEscape(obsName);
    j += "\",\"view\":\"";
    j += jsonEscape(uiView);
    j += "\",\"layer\":\"";
    j += jsonEscape(uiLayer);
    j += "\",\"zoom\":";
    j += String(uiZoom, 2);
    j += ",\"opacity\":";
    j += String(uiOpacity);
    j += ",\"filter\":\"";
    j += jsonEscape(uiFilter);
    j += "\",\"airports\":";
    j += (uiAirports ? "true" : "false");
    j += ",\"version\":\"";
    j += FW_VERSION;
    j += "\",\"chip\":\"";
    j += jsonEscape(ESP.getChipModel());
    j += "\",\"rssi\":";
    j += String(isApMode ? 0 : WiFi.RSSI());
    j += ",\"heap\":";
    j += String(ESP.getFreeHeap());
    j += ",\"minHeap\":";
    j += String(ESP.getMinFreeHeap());
    j += ",\"uptime\":";
    j += String(millis() / 1000);
    j += "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", j);
  });

  server.on("/api/config", HTTP_POST, []() {
    if (server.hasArg("lat")) {
      double v = server.arg("lat").toDouble();
      if (!isnan(v) && v >= -90.0 && v <= 90.0) obsLat = v;
    }
    if (server.hasArg("lon")) {
      double v = server.arg("lon").toDouble();
      if (!isnan(v) && v >= -180.0 && v <= 180.0) obsLon = v;
    }
    if (server.hasArg("radius")) {
      obsRadiusNm = server.arg("radius").toInt();
      if (obsRadiusNm < 2) obsRadiusNm = 2;
      if (obsRadiusNm > 250) obsRadiusNm = 250;
    }
    if (server.hasArg("name")) {
      obsName = server.arg("name");
      obsName.trim();
      if (obsName.length() == 0) obsName = "HOME BASE";
    }
    if (server.hasArg("view")) uiView = sanitizeToken(server.arg("view"), 12);
    if (server.hasArg("layer")) uiLayer = sanitizeToken(server.arg("layer"), 12);
    if (server.hasArg("zoom")) {
      uiZoom = server.arg("zoom").toDouble();
      if (uiZoom < 4.0) uiZoom = 4.0;
      if (uiZoom > 15.0) uiZoom = 15.0;
    }
    if (server.hasArg("opacity")) {
      uiOpacity = server.arg("opacity").toInt();
      if (uiOpacity < 0) uiOpacity = 0;
      if (uiOpacity > 100) uiOpacity = 100;
    }
    if (server.hasArg("filter")) uiFilter = sanitizeToken(server.arg("filter"), 16);
    if (server.hasArg("airports")) uiAirports = (server.arg("airports") == "1" || server.arg("airports") == "true");
    saveObserverConfig();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  // Auto-detect approximate observer coordinates via IP geolocation (works over plain HTTP)
  server.on("/api/geolocate", HTTP_GET, []() {
    if (isApMode) {
      server.send(503, "application/json", "{\"status\":\"fail\"}");
      return;
    }
    HTTPClient http;
    http.useHTTP10(true);
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    if (!http.begin("http://ip-api.com/json/?fields=status,city,lat,lon")) {
      server.send(502, "application/json", "{\"status\":\"fail\"}");
      return;
    }
    int code = http.GET();
    String body = (code == HTTP_CODE_OK) ? http.getString() : "{\"status\":\"fail\"}";
    http.end();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", body);
  });

  // Scan nearby Wi-Fi networks for the setup portal
  server.on("/api/wifi/scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks(false, false);
    String j = "[";
    int limit = n > 25 ? 25 : n;
    for (int i = 0; i < limit; i++) {
      if (i > 0) j += ',';
      j += "{\"ssid\":\"";
      j += jsonEscape(WiFi.SSID(i));
      j += "\",\"rssi\":";
      j += String(WiFi.RSSI(i));
      j += "}";
    }
    j += "]";
    WiFi.scanDelete();
    server.send(200, "application/json", j);
  });

  server.on("/api/wifi", HTTP_POST, []() {
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");
    ssid.trim();
    if (ssid.length() == 0) {
      server.send(400, "application/json", "{\"ok\":false}");
      return;
    }
    prefs.begin("radar_wifi", false);
    prefs.putString("ssid", ssid);
    prefs.putString("pass", pass);
    prefs.end();
    Serial.printf("[adsb] Saved Wi-Fi '%s'. Rebooting...\n", ssid.c_str());
    server.send(200, "application/json", "{\"ok\":true}");
    delay(700);
    ESP.restart();
  });

  server.on("/api/wifi/forget", HTTP_POST, []() {
    prefs.begin("radar_wifi", false);
    prefs.clear();
    prefs.end();
    server.send(200, "application/json", "{\"ok\":true}");
    delay(600);
    ESP.restart();
  });

  // Live ADS-B traffic proxy (streams api.adsb.lol with fallback to opendata.adsb.fi)
  server.on("/api/aircraft", HTTP_GET, []() {
    if (isApMode) {
      server.send(503, "application/json", "{\"error\":\"ap_mode\",\"ac\":[]}");
      return;
    }
    digitalWrite(LED_PIN, HIGH);
    double lat = server.hasArg("lat") ? server.arg("lat").toDouble() : obsLat;
    double lon = server.hasArg("lon") ? server.arg("lon").toDouble() : obsLon;
    int dist = server.hasArg("dist") ? server.arg("dist").toInt() : obsRadiusNm;
    if (dist < 10) dist = 10;
    if (dist > 250) dist = 250;

    String url1 = "https://api.adsb.lol/v2/point/" + String(lat, 4) + "/" + String(lon, 4) + "/" + String(dist);
    bool ok = streamHttpsJsonToClient(url1, 10000);
    if (!ok) {
      String url2 = "https://api.airplanes.live/v2/point/" + String(lat, 4) + "/" + String(lon, 4) + "/" + String(dist);
      ok = streamHttpsJsonToClient(url2, 10000);
    }
    if (!ok) {
      String url3 = "https://opendata.adsb.fi/api/v2/lat/" + String(lat, 4) + "/lon/" + String(lon, 4) + "/dist/" + String(dist);
      ok = streamHttpsJsonToClient(url3, 10000);
    }
    digitalWrite(LED_PIN, LOW);

    if (!ok) {
      server.send(502, "application/json", "{\"error\":\"upstream_unreachable\",\"ac\":[]}");
    }
  });

  // Enriched Aircraft Metadata + Commercial Flight ID + Live Route (hexdb.io preferred, adsbdb fallback)
  server.on("/api/meta", HTTP_GET, []() {
    if (isApMode) {
      server.send(503, "application/json", "{}");
      return;
    }
    String icao = sanitizeToken(server.arg("icao"), 10);
    String cs = sanitizeToken(server.arg("cs"), 12);
    icao.toUpperCase();
    cs.toUpperCase();

    String acJson = "null";
    String rtJson = "null";
    String hexRouteJson = "null";

    if (icao.length() >= 4) {
      String raw = fetchSmallHttpsJson("https://api.adsbdb.com/v0/aircraft/" + icao, 5000);
      if (raw.length() > 0) acJson = raw;
    }
    if (cs.length() >= 3) {
      String raw = fetchSmallHttpsJson("https://api.adsbdb.com/v0/callsign/" + cs, 5000);
      if (raw.length() > 0) rtJson = raw;

      // Cross-check fresher live route from hexdb.io (fixes stale Ryanair/easyJet routes)
      String hRaw = fetchSmallHttpsJson("https://hexdb.io/api/v1/route/iata/" + cs, 4000);
      int rIdx = hRaw.indexOf("\"route\"");
      if (rIdx >= 0) {
        int q1 = hRaw.indexOf('"', hRaw.indexOf(':', rIdx) + 1);
        int q2 = q1 >= 0 ? hRaw.indexOf('"', q1 + 1) : -1;
        if (q1 >= 0 && q2 > q1) {
          String routeStr = hRaw.substring(q1 + 1, q2);
          int dash = routeStr.indexOf('-');
          int lastDash = routeStr.lastIndexOf('-');
          if (dash > 0 && dash == lastDash) {
            String origCode = sanitizeToken(routeStr.substring(0, dash), 4);
            String destCode = sanitizeToken(routeStr.substring(dash + 1), 4);
            if (origCode.length() == 3 && destCode.length() == 3) {
              String oJson = getCachedAirportJson(origCode);
              String dJson = getCachedAirportJson(destCode);
              if (oJson.length() > 0 && dJson.length() > 0) {
                hexRouteJson = "{\"route\":\"" + origCode + "-" + destCode + "\",\"origin\":" + oJson + ",\"destination\":" + dJson + "}";
              }
            }
          }
        }
      }
    }

    String combined;
    combined.reserve(acJson.length() + rtJson.length() + hexRouteJson.length() + 60);
    combined = "{\"aircraft\":";
    combined += acJson;
    combined += ",\"route\":";
    combined += rtJson;
    combined += ",\"hexroute\":";
    combined += hexRouteJson;
    combined += "}";

    server.sendHeader("Cache-Control", "public, max-age=300");
    server.send(200, "application/json", combined);
  });

  // Historical flight trace / breadcrumb trail proxy from OpenSky Network (full flight from takeoff)
  server.on("/api/trace", HTTP_GET, []() {
    if (isApMode) {
      server.send(503, "application/json", "{\"path\":[]}");
      return;
    }
    String icao = sanitizeToken(server.arg("icao"), 10);
    icao.toLowerCase();
    if (icao.length() < 4) {
      server.send(400, "application/json", "{\"path\":[]}");
      return;
    }
    String url = "https://opensky-network.org/api/tracks/all?icao24=" + icao + "&time=0";
    if (!streamHttpsJsonToClient(url, 8000)) {
      server.send(200, "application/json", "{\"path\":[]}");
    }
  });

  server.onNotFound([]() {
    if (isApMode) {
      server.sendHeader("Location", String("http://") + deviceIp + "/setup", true);
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "text/plain", "Not found");
    }
  });

  server.begin();
}

void startApMode() {
  isApMode = true;
  connectedSsid = AP_SSID;
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID);
  delay(200);
  deviceIp = WiFi.softAPIP().toString();
  dnsServer.start(53, "*", WiFi.softAPIP());

  Serial.println("========================================");
  Serial.printf("[adsb] SETUP MODE ACTIVE: %s\n", AP_SSID);
  Serial.printf("[adsb] Open: http://%s/setup\n", deviceIp.c_str());
  Serial.println("========================================");
}

bool tryConnectSta(const String& ssid, const String& pass) {
  Serial.printf("[adsb] Connecting to Wi-Fi '%s'...", ssid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.setHostname(MDNS_HOST);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 14000) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(250);
    Serial.print('.');
  }
  digitalWrite(LED_PIN, LOW);
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    isApMode = false;
    connectedSsid = ssid;
    deviceIp = WiFi.localIP().toString();
    if (MDNS.begin(MDNS_HOST)) {
      MDNS.addService("http", "tcp", 80);
    }
    Serial.println("========================================");
    Serial.printf("[adsb] CONNECTED TO WI-FI: %s\n", ssid.c_str());
    Serial.printf("[adsb] Open: http://%s/\n", deviceIp.c_str());
    Serial.printf("[adsb] Or:   http://%s.local/\n", MDNS_HOST);
    Serial.println("========================================");
    return true;
  }
  Serial.println("[adsb] Wi-Fi timeout. Starting AP setup mode.");
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);
  delay(400);

  Serial.println("\n[adsb] Booting ESP32 Self-Contained ADS-B Aircraft Tracker...");
  loadObserverConfig();

  // Reuse saved Wi-Fi credentials from radar_wifi NVS namespace
  prefs.begin("radar_wifi", true);
  String savedSsid = prefs.getString("ssid", "");
  String savedPass = prefs.getString("pass", "");
  prefs.end();

  if (savedSsid.length() > 0) {
    if (!tryConnectSta(savedSsid, savedPass)) {
      startApMode();
    }
  } else {
    startApMode();
  }

  setupWebServer();
}

void loop() {
  if (isApMode) {
    dnsServer.processNextRequest();
  } else if (millis() - lastWifiCheckMs > 15000) {
    lastWifiCheckMs = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[adsb] Wi-Fi dropped, attempting reconnect...");
      WiFi.reconnect();
    }
  }
  server.handleClient();

  // Hold BOOT button 3 seconds to wipe Wi-Fi credentials and enter AP setup mode
  if (digitalRead(BOOT_BTN_PIN) == LOW) {
    if (bootBtnDownSince == 0) bootBtnDownSince = millis();
    if (millis() - bootBtnDownSince > 3000) {
      Serial.println("[adsb] BOOT held 3s -> Resetting Wi-Fi credentials!");
      for (int i = 0; i < 6; i++) {
        digitalWrite(LED_PIN, HIGH); delay(70);
        digitalWrite(LED_PIN, LOW); delay(70);
      }
      prefs.begin("radar_wifi", false);
      prefs.clear();
      prefs.end();
      ESP.restart();
    }
  } else {
    bootBtnDownSince = 0;
  }
}
