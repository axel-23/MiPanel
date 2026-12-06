#include "net_crypto.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ctime>
#include "app_config.h"

CoinData g_coins[MAX_COINS];
int      g_coinCount = 0;
bool     g_cryptoValid = false;
bool     g_cryptoError = false;
uint32_t g_cryptoUpdated = 0;
volatile bool g_cryptoDirty = false;
volatile bool g_cryptoForce = false;
SemaphoreHandle_t g_cryptoMutex = nullptr;
static uint32_t s_lastFetch = 0;

struct CoinDef { const char* id; const char* sym; const char* name; };
static const CoinDef kCoins[] = {
  {"bitcoin", "BTC", "Bitcoin"},
  {"ethereum", "ETH", "Ethereum"},
  {"solana", "SOL", "Solana"},
  {"binancecoin", "BNB", "BNB"},
  {"ripple", "XRP", "XRP"},
  {"dogecoin", "DOGE", "Dogecoin"},
  {"cardano", "ADA", "Cardano"},
  {"polkadot", "DOT", "Polkadot"},
  {"litecoin", "LTC", "Litecoin"},
  {"tron", "TRX", "TRON"},
  {"chainlink", "LINK", "Chainlink"},
  {"avalanche-2", "AVAX", "Avalanche"},
  {"toncoin", "TON", "Toncoin"},
  {"shiba-inu", "SHIB", "Shiba Inu"},
  {"polygon-ecosystem-token", "POL", "Polygon"},
  {"stellar", "XLM", "Stellar"},
  {"uniswap", "UNI", "Uniswap"},
  {"bitcoin-cash", "BCH", "Bitcoin Cash"},
};

String coinSymbol(const String& id) {
  for (auto& c : kCoins) if (id == c.id) return String(c.sym);
  String s = id;
  s.toUpperCase();
  if (s.length() > 5) s = s.substring(0, 5);
  return s;
}

String coinName(const String& id) {
  for (auto& c : kCoins) if (id == c.id) return String(c.name);
  String s = id;
  s.replace("-", " ");
  if (s.length()) s[0] = toupper(s[0]);
  return s;
}

static void splitCoins(const String& list, String out[], int maxN) {
  int n = 0;
  int start = 0;
  while (start < (int)list.length() && n < maxN) {
    int comma = list.indexOf(',', start);
    String id = (comma < 0) ? list.substring(start) : list.substring(start, comma);
    id.trim();
    id.toLowerCase();
    if (id.length() > 0) {
      bool dup = false;
      for (int i = 0; i < n; i++) if (out[i] == id) { dup = true; break; }
      if (!dup) out[n++] = id;
    }
    if (comma < 0) break;
    start = comma + 1;
  }
}

bool cryptoFetchNow() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String ids[8];
  int n = 0;
  String currency;
  configLock();
  splitCoins(g_cfg.coins, ids, 8);
  for (int i = 0; i < 8 && ids[i].length(); i++) n = i + 1;
  currency = g_cfg.currency;
  configUnlock();
  if (n == 0) return false;

  String idList;
  for (int i = 0; i < n; i++) {
    if (i) idList += ",";
    idList += ids[i];
  }
  String url = "https://api.coingecko.com/api/v3/simple/price?ids=" + idList +
               "&vs_currencies=" + currency +
               "&include_24hr_change=true&include_last_updated_at=true";

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(12000);
  http.setReuse(false);
  if (!http.begin(client, url)) return false;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.addHeader("User-Agent", "MiPanel/1.0 (ESP32-S3)");
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("[CRIPTO] HTTP %d\n", code);
    http.end();
    cryptoLock();
    g_cryptoError = true;
    cryptoUnlock();
    g_cryptoDirty = true;
    return false;
  }
  String payload = http.getString();
  http.end();

  DynamicJsonDocument filter(2048);
  JsonObject rootFilter = filter.to<JsonObject>();
  for (int i = 0; i < n; i++) {
    JsonObject o = rootFilter.createNestedObject(ids[i]);
    o[currency] = true;
    o[currency + "_24h_change"] = true;
  }

  DynamicJsonDocument doc(6144);
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("[CRIPTO] JSON error: %s\n", err.c_str());
    cryptoLock();
    g_cryptoError = true;
    cryptoUnlock();
    g_cryptoDirty = true;
    return false;
  }

  CoinData tmp[MAX_COINS];
  int count = 0;
  for (int i = 0; i < n && count < MAX_COINS; i++) {
    const String& id = ids[i];
    if (!doc.containsKey(id)) continue;
    JsonObject o = doc[id];
    CoinData& c = tmp[count];
    c.id = id;
    c.symbol = coinSymbol(id);
    c.name = coinName(id);
    c.price = o[currency].as<float>();
    c.change = o[currency + "_24h_change"].as<float>();
    c.valid = c.price > 0;
    if (c.valid) {
      Serial.printf("[CRIPTO] %s = %.4f %s (%+.2f%%)\n", c.symbol.c_str(), c.price,
                    currency.c_str(), c.change);
      count++;
    }
  }

  if (count == 0) {
    cryptoLock();
    g_cryptoError = true;
    cryptoUnlock();
    g_cryptoDirty = true;
    return false;
  }

  cryptoLock();
  for (int i = 0; i < count; i++) g_coins[i] = tmp[i];
  for (int i = count; i < MAX_COINS; i++) g_coins[i] = CoinData();
  g_coinCount = count;
  g_cryptoValid = true;
  g_cryptoError = false;
  g_cryptoUpdated = std::time(nullptr);
  cryptoUnlock();
  g_cryptoDirty = true;
  s_lastFetch = millis();
  return true;
}

static void cryptoTask(void* arg) {
  (void)arg;
  vTaskDelay(pdMS_TO_TICKS(5000));
  for (;;) {
    bool force = g_cryptoForce;
    if (force) g_cryptoForce = false;

    uint32_t interval = DEF_CRYPTO_SEC;
    configLock();
    interval = g_cfg.cryptoSec;
    configUnlock();

    bool due = (s_lastFetch == 0) || (millis() - s_lastFetch >= interval * 1000UL);
    if (WiFi.status() == WL_CONNECTED && (due || force)) {
      cryptoFetchNow();
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

void cryptoBegin() {
  if (!g_cryptoMutex) g_cryptoMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(cryptoTask, "crypto", 8192, nullptr, 1, nullptr, 0);
}
