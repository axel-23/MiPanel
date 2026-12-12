#pragma once
#include <Arduino.h>

#define AI_MAX_SESSIONS 5
#define AI_MAX_RESOURCES 4
#define AI_MAX_FIELDS 2
#define AI_MAX_OPTIONS 4
#define AI_MAX_EVENTS 3

struct AiEventInfo {
  String   text;
  uint32_t age;
};

struct AiSessionInfo {
  String   id;
  String   title;
  String   status;
  String   agent;
  String   model;
  String   task;
  uint32_t taskAge;
  uint32_t lastEventAt;
  uint32_t lastEventAge;
  String   project;
  String   phase;
  String   preview;
  String   previewKind;
  String   agents;
  uint32_t tokens;
  float    tokPerSec;
  uint32_t elapsed;
  String   outcome;
};

struct AiPendingPermission {
  String   id;
  String   sessionID;
  String   sessionTitle;
  String   action;
  String   message;
  String   resources[AI_MAX_RESOURCES];
  uint8_t  resourceCount;
  String   risk;
  bool     canAlways;
};

struct AiFormOption {
  String value;
  String label;
};

struct AiFormField {
  String       key;
  String       title;
  String       description;
  String       type;
  String       placeholder;
  String       defaultValue;
  bool         required;
  bool         custom;
  AiFormOption options[AI_MAX_OPTIONS];
  uint8_t      optionCount;
};

struct AiPendingForm {
  String      id;
  String      sessionID;
  String      sessionTitle;
  String      title;
  AiFormField fields[AI_MAX_FIELDS];
  uint8_t     fieldCount;
};

struct AiState {
  bool     configured;
  bool     online;
  bool     opencode;
  bool     claude;
  uint8_t  sessionCount;
  AiSessionInfo sessions[AI_MAX_SESSIONS];
  uint8_t  eventCount;
  AiEventInfo events[AI_MAX_EVENTS];
  uint8_t  pendingKind;   // 0 none, 1 permission, 2 form
  AiPendingPermission permission;
  AiPendingForm       form;
  uint16_t pendingCount;
  String   lastEvent;
  String   error;
  uint32_t updated;
};

void     aiMonitorBegin();
void     aiMonitorService();
void     aiMonitorSetActive(bool active);
bool     aiMonitorActive();
void     aiMonitorConfigChanged();
void     aiMonitorForceRefresh();
uint32_t aiMonitorVersion();
bool     aiMonitorPushConnected();
uint32_t aiMonitorPushEvents();
uint32_t aiMonitorPushLastMs();
void     aiMonitorCopy(AiState& out);

bool aiMonitorReplyPermission(const String& id, const char* decision);
bool aiMonitorReplyForm(const String& id, const String& answerJson);
String aiMonitorTest();
void   aiMonitorRequestDetail(const String& sessionID, bool force = false);
void   aiMonitorClearDetail();
void   aiMonitorClearSessions();
bool   aiMonitorDetailReady(const String& sessionID);
String aiMonitorDetailKind();
String aiMonitorDetailText();

bool   aiTokenConfigured();
String aiTokenGet();
bool   aiTokenSet(const String& token);
void   aiTokenClear();
bool   aiPinConfigured();
bool   aiPinSet(const String& pin);
void   aiPinClear();
bool   aiPinVerify(const String& pin);
