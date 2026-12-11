#include "ai_monitor.h"
#include "net_tls.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>

#include "app_config.h"
#include "wifi_manager.h"

#define AI_ACTIVE_POLL_MS 2000
#define AI_BADGE_POLL_MS  10000
#define AI_IDLE_POLL_MS   60000
#define AI_HTTP_TIMEOUT   3500
#define AI_CONNECT_TIMEOUT 2500

struct AiAction {
  uint8_t type;  // 1 permission, 2 form
  char    id[64];
  char    decision[16];
  char    answer[512];
};

static SemaphoreHandle_t s_mutex = nullptr;
static AiState           s_state;
static uint32_t          s_version = 1;
static QueueHandle_t     s_queue = nullptr;
static volatile bool     s_active = false;
static volatile bool     s_configDirty = true;
static volatile uint32_t s_lastPoll = 0;
static volatile bool     s_force = false;

static String s_url;
static String s_token;
static bool   s_notify = true;

static String s_detailSession;
static String s_detailKind;
static String s_detailText;
static bool   s_detailReady = false;
static bool   s_detailLoading = false;

static void bumpLocked() {
  s_version++;
}

static void setNotConfigured() {
  if (!s_mutex) return;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool changed = s_state.configured || s_state.online || s_state.pendingCount ||
                 s_state.sessionCount || s_state.error.length();
  s_state.configured = false;
  s_state.online = false;
  s_state.opencode = false;
  s_state.sessionCount = 0;
  s_state.pendingKind = 0;
  s_state.pendingCount = 0;
  s_state.lastEvent = "";
  s_state.error = "";
  if (changed) bumpLocked();
  xSemaphoreGive(s_mutex);
}

static void setOffline(const String& err) {
  if (!s_mutex) return;
  bool configured = s_url.length() > 0 && s_token.length() > 0;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool changed = s_state.online || s_state.error != err || s_state.pendingCount ||
                 s_state.configured != configured;
  s_state.configured = configured;
  s_state.online = false;
  s_state.error = err;
  s_state.pendingKind = 0;
  s_state.pendingCount = 0;
  if (changed) bumpLocked();
  xSemaphoreGive(s_mutex);
}

static void loadConfigSnapshot(String& url, String& token, bool& notify) {
  configLock();
  url = g_cfg.aiUrl;
  notify = g_cfg.aiNotify;
  configUnlock();
  url.trim();
  while (url.endsWith("/")) url.remove(url.length() - 1);
  token = aiTokenGet();
  token.trim();
}

static bool httpGetJson(const String& url, const String& token,
                        DynamicJsonDocument& doc, int& code, String& err) {
  if (!g_wifi.connected) {
    err = "WiFi no conectada";
    return false;
  }
  if (!url.startsWith("http://")) {
    err = "Usa http:// en la URL del puente";
    return false;
  }
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(AI_CONNECT_TIMEOUT);
  http.setTimeout(AI_HTTP_TIMEOUT);
  http.setReuse(false);
  if (!http.begin(client, url)) {
    err = "URL invalida";
    return false;
  }
  http.addHeader("X-MiPanel-Token", token);
  code = http.GET();
  if (code != 200) {
    err = code > 0 ? String("HTTP ") + code : http.errorToString(code);
    http.end();
    client.stop();
    return false;
  }
  String body = http.getString();
  http.end();
  client.stop();
  DeserializationError derr = deserializeJson(doc, body);
  if (derr) {
    err = String("JSON: ") + derr.c_str();
    return false;
  }
  return true;
}

static bool httpPostJson(const String& url, const String& token,
                         const String& body, int& code, String& err) {
  if (!g_wifi.connected) {
    err = "WiFi no conectada";
    return false;
  }
  if (!url.startsWith("http://")) {
    err = "Usa http:// en la URL del puente";
    return false;
  }
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(AI_CONNECT_TIMEOUT);
  http.setTimeout(AI_HTTP_TIMEOUT);
  http.setReuse(false);
  if (!http.begin(client, url)) {
    err = "URL invalida";
    return false;
  }
  http.addHeader("X-MiPanel-Token", token);
  http.addHeader("Content-Type", "application/json");
  code = http.POST(body);
  if (code != 200) {
    err = code > 0 ? String("HTTP ") + code : http.errorToString(code);
    http.end();
    client.stop();
    return false;
  }
  http.end();
  client.stop();
  return true;
}

static void fillState(DynamicJsonDocument& doc, AiState& next) {
  next.configured = true;
  next.online = true;
  next.error = "";
  next.opencode = doc["bridge"]["opencode"] | false;
  next.claude = (int)(doc["bridge"]["claude"] | 0) > 0;
  next.pendingCount = doc["pendingCount"] | 0;
  next.updated = (uint32_t)(doc["updated"].as<double>());
  next.lastEvent = doc["lastEvent"] | "";

  String bridgeError = doc["bridge"]["error"] | "";
  if (bridgeError.length()) next.error = bridgeError;

  next.sessionCount = 0;
  JsonArray sessions = doc["sessions"].as<JsonArray>();
  for (JsonObject s : sessions) {
    if (next.sessionCount >= AI_MAX_SESSIONS) break;
    AiSessionInfo& info = next.sessions[next.sessionCount++];
    info.id = s["id"] | "";
    info.title = s["title"] | "";
    info.status = s["status"] | "idle";
    info.agent = s["agent"] | "";
    info.model = s["model"] | "";
    info.task = s["task"] | "";
    info.taskAge = s["taskAge"] | 0;
    info.lastEventAt = (uint32_t)(s["lastEventAt"].as<double>());
    info.lastEventAge = s["lastEventAge"] | 0;
    info.project = s["project"] | "";
    info.phase = s["phase"] | "";
    info.preview = s["preview"] | "";
    info.previewKind = s["previewKind"] | "";
    info.agents = s["agents"] | "";
    info.tokens = s["tokens"] | 0;
    info.tokPerSec = s["tokPerSec"] | 0.0f;
    info.elapsed = s["elapsed"] | 0;
    info.outcome = s["outcome"] | "";
  }

  next.eventCount = 0;
  for (JsonObject ev : doc["events"].as<JsonArray>()) {
    if (next.eventCount >= AI_MAX_EVENTS) break;
    AiEventInfo& info = next.events[next.eventCount++];
    info.text = ev["text"] | "";
    info.age = ev["age"] | 0;
  }

  next.pendingKind = 0;
  next.permission.resourceCount = 0;
  next.form.fieldCount = 0;

  JsonVariant pending = doc["pending"];
  if (!pending.isNull()) {
    String kind = pending["kind"] | "";
    if (kind == "permission") {
      next.pendingKind = 1;
      AiPendingPermission& p = next.permission;
      p.id = pending["id"] | "";
      p.sessionID = pending["sessionID"] | "";
      p.sessionTitle = pending["sessionTitle"] | "";
      p.action = pending["action"] | "";
      p.message = pending["message"] | "";
      p.risk = pending["risk"]["level"] | "";
      p.resourceCount = 0;
      for (JsonVariant r : pending["resources"].as<JsonArray>()) {
        if (p.resourceCount >= AI_MAX_RESOURCES) break;
        p.resources[p.resourceCount++] = r.as<String>();
      }
      p.canAlways = pending["canAlways"] | true;
    } else if (kind == "form") {
      next.pendingKind = 2;
      AiPendingForm& f = next.form;
      f.id = pending["id"] | "";
      f.sessionID = pending["sessionID"] | "";
      f.sessionTitle = pending["sessionTitle"] | "";
      f.title = pending["title"] | "Pregunta";
      f.fieldCount = 0;
      for (JsonObject field : pending["fields"].as<JsonArray>()) {
        if (f.fieldCount >= AI_MAX_FIELDS) break;
        AiFormField& out = f.fields[f.fieldCount++];
        out.key = field["key"] | "";
        out.title = field["title"] | "";
        out.description = field["description"] | "";
        out.type = field["type"] | "string";
        out.placeholder = field["placeholder"] | "";
        out.defaultValue = field["default"].isNull() ? "" : (field["default"] | "");
        out.required = field["required"] | false;
        out.custom = field["custom"] | false;
        out.optionCount = 0;
        for (JsonObject option : field["options"].as<JsonArray>()) {
          if (out.optionCount >= AI_MAX_OPTIONS) break;
          out.options[out.optionCount].value = option["value"] | "";
          out.options[out.optionCount].label = option["label"] | "";
          out.optionCount++;
        }
      }
    }
  }
}

static void fetchState() {
  static DynamicJsonDocument doc(4096);
  doc.clear();
  int code = 0;
  String err;
  if (!httpGetJson(s_url + "/state", s_token, doc, code, err)) {
    setOffline(err);
    return;
  }

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  fillState(doc, s_state);
  bumpLocked();
  xSemaphoreGive(s_mutex);
}

static void fetchPending() {
  static DynamicJsonDocument doc(1024);
  doc.clear();
  int code = 0;
  String err;
  if (!httpGetJson(s_url + "/pending", s_token, doc, code, err)) {
    setOffline(err);
    return;
  }

  uint16_t count = doc["count"] | 0;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool changed = (count != s_state.pendingCount) || !s_state.online || s_state.error.length();
  s_state.configured = true;
  s_state.online = true;
  s_state.error = "";
  s_state.pendingCount = count;
  if (count == 0) s_state.pendingKind = 0;
  if (changed) bumpLocked();
  xSemaphoreGive(s_mutex);
}

static void fetchDetail() {
  String sid;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  sid = s_detailSession;
  xSemaphoreGive(s_mutex);
  if (!sid.length()) {
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_detailLoading = false;
    xSemaphoreGive(s_mutex);
    return;
  }
  if (!s_url.length() || !s_token.length()) {
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_detailLoading = false;
    s_detailReady = false;
    xSemaphoreGive(s_mutex);
    return;
  }

  DynamicJsonDocument doc(8192);
  doc.clear();
  int code = 0;
  String err;
  if (!httpGetJson(s_url + "/detail?session=" + sid, s_token, doc, code, err)) {
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (s_detailSession == sid) {
      s_detailLoading = false;
      s_detailReady = false;
      s_detailText = "";
      s_detailKind = "";
      bumpLocked();
    }
    xSemaphoreGive(s_mutex);
    return;
  }

  String kind = doc["kind"] | "text";
  String text = doc["text"] | "";
  if (text.length() > 4096) text = text.substring(0, 4096);

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_detailSession == sid) {
    s_detailKind = kind;
    s_detailText = text;
    s_detailReady = true;
    s_detailLoading = false;
    bumpLocked();
  }
  xSemaphoreGive(s_mutex);
}

static void processAction(const AiAction& action) {
  if (!s_url.length() || !s_token.length()) return;

  String body;
  if (action.type == 1) {
    DynamicJsonDocument doc(256);
    doc["id"] = action.id;
    doc["decision"] = action.decision;
    serializeJson(doc, body);
    int code = 0;
    String err;
    if (!httpPostJson(s_url + "/permission", s_token, body, code, err)) {
      xSemaphoreTake(s_mutex, portMAX_DELAY);
      s_state.error = err;
      if (code == 401) s_state.online = false;
      bumpLocked();
      xSemaphoreGive(s_mutex);
      return;
    }
  } else if (action.type == 2) {
    DynamicJsonDocument answer(512);
    DeserializationError aerr = deserializeJson(answer, action.answer);
    if (aerr) {
      xSemaphoreTake(s_mutex, portMAX_DELAY);
      s_state.error = "Respuesta invalida";
      bumpLocked();
      xSemaphoreGive(s_mutex);
      return;
    }
    DynamicJsonDocument doc(768);
    doc["id"] = action.id;
    doc["answer"] = answer.as<JsonVariant>();
    serializeJson(doc, body);
    int code = 0;
    String err;
    if (!httpPostJson(s_url + "/form", s_token, body, code, err)) {
      xSemaphoreTake(s_mutex, portMAX_DELAY);
      s_state.error = err;
      if (code == 401) s_state.online = false;
      bumpLocked();
      xSemaphoreGive(s_mutex);
      return;
    }
  }

  s_force = true;
  s_lastPoll = 0;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_state.error = "";
  bumpLocked();
  xSemaphoreGive(s_mutex);
}

void aiMonitorService() {
  if (!s_mutex) return;

  if (s_configDirty) {
    loadConfigSnapshot(s_url, s_token, s_notify);
    s_configDirty = false;
    s_lastPoll = 0;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_detailSession = "";
    s_detailKind = "";
    s_detailText = "";
    s_detailReady = false;
    s_detailLoading = false;
    bumpLocked();
    xSemaphoreGive(s_mutex);
  }

  bool active = s_active;
  uint32_t interval = active ? AI_ACTIVE_POLL_MS : (s_notify ? AI_BADGE_POLL_MS : AI_IDLE_POLL_MS);
  uint32_t now = millis();

  // No competir por buffers WiFi internos con un handshake TLS en curso.
  if (!tlsActive() && (s_force || (now - s_lastPoll) >= interval)) {
    s_force = false;
    s_lastPoll = now;
    if (!s_url.length() || !s_token.length()) {
      setNotConfigured();
    } else if (active) {
      fetchState();
    } else {
      fetchPending();
    }
  }

  AiAction action;
  if (s_queue && xQueueReceive(s_queue, &action, 0) == pdTRUE) {
    processAction(action);
  }

  bool needDetail = false;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  needDetail = s_detailLoading;
  xSemaphoreGive(s_mutex);
  if (needDetail && !tlsActive()) fetchDetail();
}

void aiMonitorBegin() {
  if (!s_mutex) s_mutex = xSemaphoreCreateMutex();
  if (!s_queue) s_queue = xQueueCreate(4, sizeof(AiAction));
  s_state = AiState();
  s_state.configured = false;
  s_state.online = false;
  s_state.pendingCount = 0;
  s_version = 1;
  s_configDirty = true;
  s_lastPoll = 0;
  s_detailSession = "";
  s_detailKind = "";
  s_detailText = "";
  s_detailReady = false;
  s_detailLoading = false;
}

void aiMonitorSetActive(bool active) {
  s_active = active;
  s_lastPoll = 0;
  if (active) s_force = true;
}

bool aiMonitorActive() { return s_active; }

void aiMonitorConfigChanged() {
  s_configDirty = true;
  s_lastPoll = 0;
}

void aiMonitorForceRefresh() {
  s_force = true;
  s_lastPoll = 0;
}

uint32_t aiMonitorVersion() {
  if (!s_mutex) return 0;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  uint32_t v = s_version;
  xSemaphoreGive(s_mutex);
  return v;
}

void aiMonitorCopy(AiState& out) {
  if (!s_mutex) return;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  out = s_state;
  xSemaphoreGive(s_mutex);
}

void aiMonitorRequestDetail(const String& sessionID, bool force) {
  if (!s_mutex || !sessionID.length()) return;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_detailSession != sessionID) {
    s_detailSession = sessionID;
    s_detailKind = "";
    s_detailText = "";
    s_detailReady = false;
  }
  if (force || !s_detailReady) s_detailLoading = true;
  bumpLocked();
  xSemaphoreGive(s_mutex);
}

void aiMonitorClearSessions() {
  if (!s_mutex) return;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_state.sessionCount = 0;
  for (int i = 0; i < AI_MAX_SESSIONS; i++) s_state.sessions[i] = AiSessionInfo();
  s_state.eventCount = 0;
  for (int i = 0; i < AI_MAX_EVENTS; i++) s_state.events[i] = AiEventInfo();
  s_state.lastEvent = "";
  bumpLocked();
  xSemaphoreGive(s_mutex);
}

void aiMonitorClearDetail() {
  if (!s_mutex) return;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool changed = s_detailSession.length() || s_detailText.length() ||
                 s_detailKind.length() || s_detailReady || s_detailLoading;
  s_detailSession = "";
  s_detailKind = "";
  s_detailText = "";
  s_detailReady = false;
  s_detailLoading = false;
  if (changed) bumpLocked();
  xSemaphoreGive(s_mutex);
}

bool aiMonitorDetailReady(const String& sessionID) {
  if (!s_mutex) return false;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool ready = (s_detailSession == sessionID && s_detailReady);
  xSemaphoreGive(s_mutex);
  return ready;
}

String aiMonitorDetailKind() {
  if (!s_mutex) return String();
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  String kind = s_detailKind;
  xSemaphoreGive(s_mutex);
  return kind;
}

String aiMonitorDetailText() {
  if (!s_mutex) return String();
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  String text = s_detailText;
  xSemaphoreGive(s_mutex);
  return text;
}

bool aiMonitorReplyPermission(const String& id, const char* decision) {
  if (!s_queue || id.length() == 0 || !decision) return false;
  AiAction action{};
  action.type = 1;
  strncpy(action.id, id.c_str(), sizeof(action.id) - 1);
  strncpy(action.decision, decision, sizeof(action.decision) - 1);
  return xQueueSend(s_queue, &action, 0) == pdTRUE;
}

bool aiMonitorReplyForm(const String& id, const String& answerJson) {
  if (!s_queue || id.length() == 0 || answerJson.length() == 0) return false;
  if (answerJson.length() >= (int)sizeof(AiAction::answer)) return false;
  AiAction action{};
  action.type = 2;
  strncpy(action.id, id.c_str(), sizeof(action.id) - 1);
  strncpy(action.answer, answerJson.c_str(), sizeof(action.answer) - 1);
  return xQueueSend(s_queue, &action, 0) == pdTRUE;
}

String aiMonitorTest() {
  String url, token;
  bool notify;
  loadConfigSnapshot(url, token, notify);

  DynamicJsonDocument out(512);
  if (!url.length() || !token.length()) {
    out["ok"] = false;
    out["error"] = "Configura URL y token";
  } else if (!g_wifi.connected) {
    out["ok"] = false;
    out["error"] = "WiFi no conectada";
  } else {
    DynamicJsonDocument doc(2048);
    int code = 0;
    String err;
    if (httpGetJson(url + "/health", token, doc, code, err)) {
      out["ok"] = true;
      out["opencode"] = doc["opencode"] | false;
      out["sessions"] = doc["sessions"] | 0;
      out["pending"] = doc["pending"] | 0;
      out["bridgeError"] = doc["error"] | "";
    } else {
      out["ok"] = false;
      out["error"] = err;
    }
  }
  String body;
  serializeJson(out, body);
  return body;
}

bool aiTokenConfigured() {
  String token = aiTokenGet();
  return token.length() > 0;
}

String aiTokenGet() {
  Preferences p;
  if (!p.begin("mipanel", true)) return String("");
  String token = p.getString("aiToken", "");
  p.end();
  token.trim();
  return token;
}

bool aiTokenSet(const String& token) {
  String t = token;
  t.trim();
  if (t.length() == 0 || t.length() > 128) return false;
  Preferences p;
  if (!p.begin("mipanel", false)) return false;
  p.putString("aiToken", t);
  p.end();
  s_configDirty = true;
  s_lastPoll = 0;
  return true;
}

void aiTokenClear() {
  Preferences p;
  if (p.begin("mipanel", false)) {
    p.remove("aiToken");
    p.end();
  }
  s_configDirty = true;
  s_lastPoll = 0;
}

bool aiPinConfigured() {
  Preferences p;
  if (!p.begin("mipanel", true)) return false;
  String pin = p.getString("aiPin", "");
  p.end();
  return pin.length() >= 4;
}

bool aiPinSet(const String& pin) {
  String value = pin;
  value.trim();
  if (value.length() < 4 || value.length() > 8) return false;
  for (size_t i = 0; i < value.length(); i++) {
    if (value[i] < '0' || value[i] > '9') return false;
  }
  Preferences p;
  if (!p.begin("mipanel", false)) return false;
  p.putString("aiPin", value);
  p.end();
  return true;
}

void aiPinClear() {
  Preferences p;
  if (p.begin("mipanel", false)) {
    p.remove("aiPin");
    p.end();
  }
}

bool aiPinVerify(const String& pin) {
  Preferences p;
  if (!p.begin("mipanel", true)) return false;
  String stored = p.getString("aiPin", "");
  p.end();
  return stored.length() >= 4 && stored == pin;
}
