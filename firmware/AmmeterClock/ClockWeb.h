#pragma once
#include "ClockPage.h"

// A single request at a time, with bounded input, output, and receive time.
WiFiServer clockServer(80);
WiFiClient webClient;
constexpr size_t MAX_WEB_HEADERS = 2048, MAX_WEB_BODY = 2048;
char webRequest[MAX_WEB_HEADERS+MAX_WEB_BODY+1];
size_t requestUsed = 0, bodyOffset = 0;
uint32_t requestStarted = 0, lastWebPoll = 0;
uint32_t listenerRetryAt = 0, responseStarted = 0;
const char *responseData = nullptr;
size_t responseLength = 0, headersLength = 0;
char responseHeaders[560];
bool restartSetupAfterReply = false;
struct WebRequest {
  enum { Page, Command, Timezone, Password } route;
  size_t length;
} request = {};

class WebReply : public Print {
public:
  char data[4096];
  size_t used = 0;
  bool full = false;
  size_t write(uint8_t byte) override {
    if (used == sizeof(data)-1) { full = true; return 0; }
    data[used++] = char(byte);
    data[used] = 0;
    return 1;
  }
  void reset() { used = 0; full = false; data[0] = 0; }
};
WebReply webReply;

static void closeWebClient() {
  if (webClient) webClient.stop();
  webClient = WiFiClient();
  memset(webRequest,0,requestUsed);
  requestUsed = bodyOffset = 0;
  request = {};
  responseData = nullptr;
  headersLength = responseLength = 0;
  if (restartSetupAfterReply) {
    restartSetupAfterReply = false;
    if (wifiEnabled && radioMode == RadioMode::Setup && radioAction == RadioAction::None)
      queueRadio(RadioAction::Setup,100);
  }
}

static void closeClockWeb() {
  closeWebClient();
  if (clockServer) clockServer.end();
  listenerRetryAt = millis();
}

static void sendHttp(const char *status, const char *type, const char *data, size_t length) {
  int size = snprintf(responseHeaders,sizeof(responseHeaders),
    "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n"
    "Cache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
    "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
    "connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'\r\n\r\n",
    status,type,unsigned(length));
  if (size <= 0 || size_t(size) >= sizeof(responseHeaders)) {
    closeWebClient();
    return;
  }
  headersLength = size_t(size);
  responseData = data;
  responseLength = length;
  responseStarted = millis();
}

static void writeHttpChunk(uint32_t now) {
  if (uint32_t(now-responseStarted) >= 8000) { closeWebClient(); return; }
  if (headersLength) {
    size_t written = webClient.write(reinterpret_cast<const uint8_t*>(responseHeaders),headersLength);
    if (written != headersLength) closeWebClient();
    headersLength = 0;
    return;
  }
  size_t count = responseLength > 512 ? 512 : responseLength;
  if (count && webClient.write(reinterpret_cast<const uint8_t*>(responseData),count) != count) {
    closeWebClient();
    return;
  }
  responseData += count;
  responseLength -= count;
  if (!responseLength) closeWebClient();
}

static void webError(const char *status, const char *message) {
  sendHttp(status,"text/plain; charset=utf-8",message,strlen(message));
}

static bool validWebKey(const char *key) {
  const char *current = clockPassword();
  size_t length = strlen(current);
  if (!key || !length || strlen(key) != length) return false;
  uint8_t difference = 0;
  for (size_t i = 0; i < length; ++i)
    difference |= uint8_t(key[i] ^ current[i]);
  return difference == 0;
}

static bool readWebHeaders() {
  char *end = strstr(webRequest,"\r\n\r\n");
  if (!end) return false;
  bodyOffset = end+4-webRequest;
  if (bodyOffset > MAX_WEB_HEADERS) {
    webError("431 Request Header Fields Too Large","Headers are too large.");
    return false;
  }
  *end = 0;
  char *line = webRequest;
  char *next = strstr(line,"\r\n");
  if (next) { *next = 0; next += 2; }

  if (!strcmp(line,"GET / HTTP/1.1")) request.route = WebRequest::Page;
  else if (!strcmp(line,"POST /command HTTP/1.1")) request.route = WebRequest::Command;
  else if (!strcmp(line,"POST /timezone HTTP/1.1")) request.route = WebRequest::Timezone;
  else if (!strcmp(line,"POST /password HTTP/1.1")) request.route = WebRequest::Password;
  else {
    webError("404 Not Found","Open the clock settings page at /.");
    return false;
  }

  const char *host = nullptr, *origin = nullptr, *key = nullptr;
  const char *contentLength = nullptr, *contentType = nullptr, *clockRequest = nullptr;
  for (line = next; line; line = next) {
    next = strstr(line,"\r\n");
    if (next) { *next = 0; next += 2; }
    char *value = strchr(line,':');
    if (!value) { webError("400 Bad Request","Invalid request headers."); return false; }
    *value++ = 0;
    while (*value == ' ' || *value == '\t') ++value;
    const char **field = nullptr;
    if (!strcasecmp(line,"Host")) field = &host;
    else if (!strcasecmp(line,"Origin")) field = &origin;
    else if (!strcasecmp(line,"X-Clock-Key")) field = &key;
    else if (!strcasecmp(line,"X-Clock-Request")) field = &clockRequest;
    else if (!strcasecmp(line,"Content-Length")) field = &contentLength;
    else if (!strcasecmp(line,"Content-Type")) field = &contentType;
    else if (!strcasecmp(line,"Transfer-Encoding")) {
      webError("400 Bad Request","Unsupported transfer encoding.");
      return false;
    }
    if (!field) continue;
    if (*field) { webError("400 Bad Request","Duplicate request header."); return false; }
    *field = value;
  }

  if (!host || strcmp(host,webAddress)) {
    webError("403 Forbidden","Open the clock's numeric IP address directly.");
    return false;
  }
  if (request.route == WebRequest::Page) {
    if (contentLength && strcmp(contentLength,"0")) {
      webError("400 Bad Request","Unexpected request body.");
      return false;
    }
    return true;
  }

  char expectedOrigin[24];
  snprintf(expectedOrigin,sizeof(expectedOrigin),"http://%s",webAddress);
  if (!origin || strcmp(origin,expectedOrigin) || !clockRequest || strcmp(clockRequest,"1")) {
    webError("403 Forbidden","Open the settings page directly on the clock.");
    return false;
  }
  bool changingPassword = request.route == WebRequest::Password;
  if ((changingPassword || radioMode != RadioMode::Setup) && !validWebKey(key)) {
    webError("401 Unauthorized",changingPassword ? "The current clock password does not match." :
      "Enter the current clock password. Use the setup card for the original password or the USB setup tool for the current one.");
    return false;
  }
  long length, maxLength = changingPassword ? ClockPassword::MAX_LENGTH : MAX_WEB_BODY;
  if (!contentType || strcmp(contentType,"text/plain") || !contentLength ||
      strspn(contentLength,"0123456789") != strlen(contentLength) ||
      !number(contentLength,1,maxLength,length)) {
    webError("400 Bad Request","Invalid request body.");
    return false;
  }
  request.length = size_t(length);
  return true;
}

static void changeClockPassword(Print &reply, const char *password) {
  if (calActive || testActive) { error(reply,F("finish_meter_test_first")); return; }
  if (radioAction != RadioAction::None || trial.ssid[0]) { error(reply,F("wifi_join_in_progress")); return; }
  if (!ClockPassword::acceptable(password)) { error(reply,F("clock_password_format")); return; }
  if (!strcmp(password,clockPassword())) { error(reply,F("clock_password_same")); return; }
  if (!ClockPassword::save(password)) { error(reply,F("clock_password_storage")); return; }
  restartSetupAfterReply = radioMode == RadioMode::Setup;
  ok(reply);
}

static void uploadTimezone(Print &reply, char *batch) {
  if (TimeZoneStore::pending >= 0) {
    error(reply,F("timezone_upload_in_progress"));
    return;
  }
  // One HTTP request owns the entire transaction. Incomplete drafts never commit.
  const __FlashStringHelper *failure = F("invalid_timezone_command");
  char *line = batch;
  char *end = strchr(line,'\n');
  if (end && !strncmp(line,"BEGIN ",6)) {
    *end = 0;
    failure = timezoneCommand(line);
    line = end+1;
    while (!failure && !strncmp(line,"ADD ",4) && (end = strchr(line,'\n'))) {
      *end = 0;
      failure = timezoneCommand(line);
      line = end+1;
    }
    if (!failure) failure = !strcmp(line,"SAVE") ? timezoneCommand(line) : F("invalid_timezone_command");
  }
  if (failure) {
    TimeZoneStore::pending = -1;
    error(reply,failure);
  } else ok(reply);
}

static void dispatchWebRequest() {
  lastWebRequest = millis();
  if (request.route == WebRequest::Page) {
    sendHttp("200 OK","text/html; charset=utf-8",CLOCK_PAGE,strlen(CLOCK_PAGE));
    return;
  }
  char *body = webRequest+bodyOffset;
  bool isCommand = request.route == WebRequest::Command;
  if (isCommand && request.length >= sizeof(inputLine)) {
    webError("413 Content Too Large","Clock command is too long.");
    return;
  }
  for (size_t i = 0; i < request.length; ++i) {
    if (body[i] >= 32 && body[i] <= 126) continue;
    if (request.route == WebRequest::Timezone && body[i] == '\n') continue;
    webError("400 Bad Request","Invalid character in clock command.");
    return;
  }
  webReply.reset();
  if (isCommand) command(webReply,body,true);
  else if (request.route == WebRequest::Timezone) uploadTimezone(webReply,body);
  else changeClockPassword(webReply,body);

  if (webReply.full || !webReply.used) {
    webError("400 Bad Request","Invalid clock request.");
  } else if (!strncmp(webReply.data,"OK ",3)) {
    sendHttp("200 OK","application/json",webReply.data+3,webReply.used-3);
  } else {
    sendHttp("409 Conflict","text/plain; charset=utf-8",webReply.data+4,webReply.used-4);
  }
}

static void webTick(uint32_t now) {
  if ((!wifiEnabled && !responseData) || !webAddress[0] || !strcmp(webAddress,"0.0.0.0") || !wifiIdentity.key[0] ||
      uint32_t(now-lastWebPoll) < 35) return;
  lastWebPoll = now;
  if (!clockServer) {
    if (int32_t(now-listenerRetryAt) < 0) return;
    clockServer.begin();
    if (!clockServer) { listenerRetryAt = now+1000; return; }
  }
  if (responseData) { writeHttpChunk(now); return; }
  if (!webClient) {
    webClient = clockServer.accept();
    if (!webClient) return;
    requestStarted = now;
  }
  if (uint32_t(now-requestStarted) >= 3000) { closeWebClient(); return; }
  int available = webClient.available();
  if (available <= 0) return;
  size_t space = sizeof(webRequest)-1-requestUsed;
  size_t take = available > 512 ? 512 : size_t(available);
  if (take > space) take = space;
  int received = take ? webClient.read(reinterpret_cast<uint8_t*>(webRequest+requestUsed),take) : 0;
  if (received <= 0) { closeWebClient(); return; }
  if (memchr(webRequest+requestUsed,0,received)) {
    requestUsed += received;
    webError("400 Bad Request","Invalid NUL byte.");
    return;
  }
  requestUsed += received;
  webRequest[requestUsed] = 0;
  if (!bodyOffset && !readWebHeaders()) {
    if (!responseData && requestUsed >= MAX_WEB_HEADERS)
      webError("431 Request Header Fields Too Large","Headers are too large.");
    return;
  }
  if (requestUsed == bodyOffset+request.length) dispatchWebRequest();
  else if (requestUsed > bodyOffset+request.length)
    webError("400 Bad Request","Unexpected request bytes.");
}
