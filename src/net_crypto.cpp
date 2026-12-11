#include "net_crypto.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "net_tls.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <ctime>
#include "app_config.h"

CoinData g_coins[MAX_COINS];
int      g_coinCount = 0;
bool     g_cryptoValid = false;
bool     g_cryptoError = false;
uint32_t g_cryptoUpdated = 0;
uint32_t g_cryptoSeq = 0;
volatile bool g_cryptoDirty = false;
volatile bool g_cryptoForce = false;
SemaphoreHandle_t g_cryptoMutex = nullptr;
static uint32_t s_lastFetch = 0;

CoinHistory g_history;
CoinHistory g_webHistory;
volatile bool g_historyDirty = false;
static volatile bool s_histPending = false;
static String s_histId;
static int    s_histRange = 0;
static volatile bool s_webHistPending = false;
static String s_webHistId;
static int    s_webHistRange = 0;
static uint32_t s_lastHistFetch = 0;

// HTTPClient decodifica chunked al escribir en un Stream. Guardar el cuerpo en
// PSRAM evita un String grande en heap interno que fragmenta el siguiente TLS.
class PsramBufferStream : public Stream {
 public:
  explicit PsramBufferStream(size_t cap) : cap(cap), len(0) {
    buf = (uint8_t*)heap_caps_malloc(cap + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  ~PsramBufferStream() { if (buf) free(buf); }
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* data, size_t size) override {
    if (!buf) return 0;
    size_t n = size;
    if (len + n > cap) n = cap - len;
    if (n) { memcpy(buf + len, data, n); len += n; }
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
  uint8_t* buf;
  size_t cap;
  size_t len;
};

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
  {"monero", "XMR", "Monero"},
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

  TlsGuard tls(20000);
  if (!tls.ok) {
    Serial.println("[CRIPTO] TLS ocupado");
    return false;
  }
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(12000);
  http.setReuse(false);
  if (!http.begin(client, url)) {
    s_lastFetch = millis();
    return false;
  }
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
    s_lastFetch = millis();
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
    s_lastFetch = millis();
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
    s_lastFetch = millis();
    return false;
  }

  cryptoLock();
  for (int i = 0; i < count; i++) g_coins[i] = tmp[i];
  for (int i = count; i < MAX_COINS; i++) g_coins[i] = CoinData();
  g_coinCount = count;
  g_cryptoValid = true;
  g_cryptoError = false;
  g_cryptoUpdated = std::time(nullptr);
  g_cryptoSeq++;
  cryptoUnlock();
  g_cryptoDirty = true;
  s_lastFetch = millis();
  return true;
}

bool cryptoHistoryRequest(const String& id, int range) {
  if (WiFi.status() != WL_CONNECTED) return false;
  cryptoLock();
  g_history.id = id;
  g_history.range = range;
  g_history.valid = false;
  g_history.loading = true;
  g_history.error = false;
  g_history.errorText = "";
  g_history.count = 0;
  cryptoUnlock();
  s_histId = id;
  s_histRange = range;
  s_histPending = true;
  g_historyDirty = true;
  Serial.printf("[CRIPTO] historia req %s rango %d heap=%u\n", id.c_str(), range,
                (unsigned)ESP.getFreeHeap());
  return true;
}

void cryptoHistoryGet(CoinHistory& out) {
  cryptoLock();
  out = g_history;
  cryptoUnlock();
}

bool cryptoWebHistoryRequest(const String& id, int range) {
  if (WiFi.status() != WL_CONNECTED) return false;
  cryptoLock();
  g_webHistory.id = id;
  g_webHistory.range = range;
  g_webHistory.valid = false;
  g_webHistory.loading = true;
  g_webHistory.error = false;
  g_webHistory.errorText = "";
  g_webHistory.count = 0;
  cryptoUnlock();
  s_webHistId = id;
  s_webHistRange = range;
  s_webHistPending = true;
  Serial.printf("[CRIPTO] historia web req %s rango %d\n", id.c_str(), range);
  return true;
}

void cryptoWebHistoryGet(CoinHistory& out) {
  cryptoLock();
  out = g_webHistory;
  cryptoUnlock();
}

static bool cryptoFetchHistory(const String& id, int range, CoinHistory* target) {
  if (!target) return false;
  int days = range == 0 ? 1 : (range == 1 ? 7 : (range == 2 ? 30 : 365));
  String currency;
  configLock();
  currency = g_cfg.currency;
  configUnlock();

  String extra = (range >= 2) ? "&interval=daily" : "";
  String url = "https://api.coingecko.com/api/v3/coins/" + id +
               "/market_chart?vs_currency=" + currency + "&days=" + String(days) + extra;
  Serial.printf("[CRIPTO] historia fetch %s heap=%u psram=%u\n", url.c_str(),
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  TlsGuard tls(20000);
  if (!tls.ok) {
    Serial.println("[CRIPTO] historia TLS ocupado");
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = "TLS ocupado";
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) {
      s_histPending = true;
      g_historyDirty = true;
    } else if (target == &g_webHistory) {
      s_webHistPending = true;
    }
    return false;
  }
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  http.setReuse(false);
  if (!http.begin(client, url)) {
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = "http.begin";
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) g_historyDirty = true;
    return false;
  }
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.addHeader("User-Agent", "MiPanel/1.0 (ESP32-S3)");
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("[CRIPTO] historia HTTP %d\n", code);
    http.end();
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = String("HTTP ") + code;
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) g_historyDirty = true;
    return false;
  }
  DynamicJsonDocument filter(256);
  filter["prices"] = true;
  filter["total_volumes"] = true;
  struct PsramAllocator {
    void* allocate(size_t size) { return heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
    void deallocate(void* p) { free(p); }
    void* reallocate(void* p, size_t size) { return heap_caps_realloc(p, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
  };
  PsramBufferStream body(196608);
  int written = http.writeToStream(&body);
  http.end();
  Serial.printf("[CRIPTO] historia body=%u written=%d heap=%u largest=%u\n",
                (unsigned)body.len, written,
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!body.buf || written < 0 || body.len < 2) {
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = !body.buf ? String("Sin PSRAM") : (String("HTTP ") + written);
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) g_historyDirty = true;
    return false;
  }
  body.buf[body.len] = 0;
  BasicJsonDocument<PsramAllocator> doc(131072);
  DeserializationError err = deserializeJson(doc, (const char*)body.buf, body.len,
                                             DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("[CRIPTO] historia JSON: %s\n", err.c_str());
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = String("JSON ") + err.c_str();
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) g_historyDirty = true;
    return false;
  }
  JsonArray prices = doc["prices"].as<JsonArray>();
  JsonArray volumes = doc["total_volumes"].as<JsonArray>();
  int total = prices.size();
  int volTotal = volumes.size();
  if (total < 2) {
    String keys;
    JsonObject root = doc.as<JsonObject>();
    for (JsonPair kv : root) { keys += kv.key().c_str(); keys += ","; }
    Serial.printf("[CRIPTO] historia sin precios: keys=%s\n", keys.c_str());
    cryptoLock();
    target->loading = false;
    target->error = true;
    target->errorText = String("Sin datos (") + keys + ")";
    target->fetchedAt = millis();
    cryptoUnlock();
    if (target == &g_history) g_historyDirty = true;
    return false;
  }

  CoinHistory h;
  h.id = id;
  h.range = range;
  h.count = total < HIST_POINTS ? total : HIST_POINTS;
  h.valid = true;
  h.loading = false;
  h.error = false;
  h.errorText = "";
  h.min = 1e30f;
  h.max = -1e30f;
  h.volMax = 0;
  for (int i = 0; i < h.count; i++) {
    int idx = (int)((long)i * (total - 1) / (h.count - 1));
    float v = prices[idx][1].as<float>();
    h.points[i] = v;
    if (v < h.min) h.min = v;
    if (v > h.max) h.max = v;
    float vol = (idx < volTotal) ? volumes[idx][1].as<float>() : 0;
    h.volumes[i] = vol;
    if (vol > h.volMax) h.volMax = vol;
  }
  // CoinGecko devuelve milisegundos; se guardan segundos para no desbordar 32 bits.
  h.firstTs = (uint32_t)(prices[0][0].as<double>() / 1000.0);
  h.lastTs = (uint32_t)(prices[total - 1][0].as<double>() / 1000.0);
  h.change = h.points[0] > 0 ? ((h.points[h.count - 1] - h.points[0]) / h.points[0]) * 100.0f : 0;
  h.fetchedAt = millis();
  cryptoLock();
  *target = h;
  cryptoUnlock();
  if (target == &g_history) g_historyDirty = true;
  Serial.printf("[CRIPTO] historia %s rango %d: %d puntos\n", id.c_str(), range, h.count);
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

    // Espaciar las peticiones de historico para respetar el limite publico de
    // CoinGecko (una sola peticion cada ~9 s).
    if (s_histPending && millis() - s_lastHistFetch >= 8000UL) {
      s_histPending = false;
      s_lastHistFetch = millis();
      cryptoFetchHistory(s_histId, s_histRange, &g_history);
    }
    if (s_webHistPending && millis() - s_lastHistFetch >= 8000UL) {
      s_webHistPending = false;
      s_lastHistFetch = millis();
      cryptoFetchHistory(s_webHistId, s_webHistRange, &g_webHistory);
    }
    bool due = (s_lastFetch == 0) || (millis() - s_lastFetch >= interval * 1000UL);
    if (WiFi.status() == WL_CONNECTED && (due || force)) {
      cryptoFetchNow();
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

void cryptoBegin() {
  if (!g_cryptoMutex) g_cryptoMutex = xSemaphoreCreateMutex();
  // 8 KB bastan; una pila mayor fragmenta el heap interno que necesita TLS.
  xTaskCreatePinnedToCore(cryptoTask, "crypto", 8192, nullptr, 1, nullptr, 0);
}
