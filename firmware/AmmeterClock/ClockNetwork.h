#pragma once
#include "ClockPassword.h"

// This record lives between the legacy settings and the named-zone banks.
constexpr int WIFI_ENABLED_BYTE = 120, WIFI_IDENTITY_BASE = 124;
constexpr uint8_t WIFI_OFF_MARKER = 0xa5, WIFI_IDENTITY_MARKER = 0x53;
constexpr uint32_t JOIN_TIMEOUT = 20000, AP_RETRY_INTERVAL = 300000;
constexpr size_t SETUP_KEY_LENGTH = 24;
struct WifiIdentity {
  char id[5];
  char key[SETUP_KEY_LENGTH+1];
};
static_assert(sizeof(Settings) <= WIFI_ENABLED_BYTE &&
              WIFI_IDENTITY_BASE + 1 + sizeof(WifiIdentity) <= TimeZoneStore::BASE,
              "Wi-Fi settings overlap EEPROM records");
WifiIdentity wifiIdentity = {};
static const char *clockPassword() {
  return ClockPassword::active >= 0 ? ClockPassword::current.password : wifiIdentity.key;
}
bool wifiEnabled = true, joinFailed = false, setupRequested = false;
char setupSsid[24] = {}, hostname[16] = {}, wifiFirmware[12] = {};
char webAddress[16] = {}, homeAddress[16] = {};

enum class RadioMode { Idle, Connecting, Station, Setup };
enum class RadioAction { None, Stop, Saved, Setup, Trial };
RadioMode radioMode = RadioMode::Idle;
RadioAction radioAction = RadioAction::None;
uint32_t radioActionAt = 0, joinStarted = 0, lastNetwork = 0, lastNtpTick = 0;
uint32_t setupStarted = 0, lastWebRequest = 0, lastAddressCheck = 0;
struct NetworkTrial {
  char ssid[33];
  char password[65];
  bool returnToSetup;
} trial = {};

static bool wifiHex(const char *s, size_t length) {
  for (size_t i = 0; i < length; ++i)
    if (!s[i] || !strchr("0123456789abcdefABCDEF",s[i])) return false;
  return !s[length];
}

static bool loadWifiIdentity() {
  uint8_t marker;
  EEPROM.get(WIFI_IDENTITY_BASE,marker);
  EEPROM.get(WIFI_IDENTITY_BASE+1,wifiIdentity);
  if (marker == WIFI_IDENTITY_MARKER && wifiHex(wifiIdentity.id,4) &&
      wifiHex(wifiIdentity.key,SETUP_KEY_LENGTH)) return true;

  // The R4 core uses the hardware RNG unless randomSeed() has been called.
  // Leave the access point unavailable if the RNG reports an error.
  char hex[29];
  uint16_t first = 0;
  bool varied = false;
  for (uint8_t i = 0; i < 7; ++i) {
    long value = random(65536L);
    if (value < 0 || value > 65535L) { wifiIdentity = {}; return false; }
    if (i == 0) first = value;
    else if (i < 6 && value != first) varied = true;
    snprintf(hex+4*i,5,"%04x",unsigned(value));
  }
  if (!varied) { wifiIdentity = {}; return false; }
  memcpy(wifiIdentity.key,hex,SETUP_KEY_LENGTH);
  wifiIdentity.key[SETUP_KEY_LENGTH] = 0;
  memcpy(wifiIdentity.id,hex+SETUP_KEY_LENGTH,sizeof(wifiIdentity.id));
  EEPROM.update(WIFI_IDENTITY_BASE,0);
  const auto *bytes = reinterpret_cast<const uint8_t*>(&wifiIdentity);
  for (size_t i = 0; i < sizeof(wifiIdentity); ++i) EEPROM.update(WIFI_IDENTITY_BASE+1+i,bytes[i]);
  EEPROM.update(WIFI_IDENTITY_BASE,WIFI_IDENTITY_MARKER);
  return true;
}

static bool setModemMode(uint8_t mode) {
#if defined(ARDUINO_ARCH_RENESAS) || defined(ARDUINO_ARCH_RENESAS_UNO)
  // WiFi.end() clears sockets and disconnects stations/APs. The bridge's mode
  // command also explicitly turns the radio off (mode 0).
  std::string result;
  return modem.write(std::string(PROMPT(_MODE)),result,"%s%d\r\n",CMD_WRITE(_MODE),mode);
#else
  return WiFi.setMode(mode); // host test modem
#endif
}

static void queueRadio(RadioAction action, uint32_t delayMs = 0) {
  radioAction = action;
  radioActionAt = millis()+delayMs;
}

static void loadNetworkSettings() {
  uint8_t marker;
  EEPROM.get(WIFI_ENABLED_BYTE,marker);
  wifiEnabled = marker != WIFI_OFF_MARKER;
  if (loadWifiIdentity()) {
    snprintf(setupSsid,sizeof(setupSsid),"AmmeterClock-%s",wifiIdentity.id);
    snprintf(hostname,sizeof(hostname),"clock-%s",wifiIdentity.id);
  }
  ClockPassword::load();
  strncpy(wifiFirmware,WiFi.firmwareVersion(),sizeof(wifiFirmware)-1);
  queueRadio(wifiEnabled ? RadioAction::Saved : RadioAction::Stop);
}

static void setAddress(char (&address)[16], IPAddress ip) {
  snprintf(address,sizeof(address),"%u.%u.%u.%u",
           unsigned(ip[0]),unsigned(ip[1]),unsigned(ip[2]),unsigned(ip[3]));
}

// ClockWeb owns the listener and the currently accepted TCP connection.
static void closeClockWeb();
static void stopNtpSocket() {
  if (udpReady) udp.stop();
  udpReady = ntpWaiting = false;
  ntpDue = true;
}

static void resetRadio() {
  closeClockWeb();
  stopNtpSocket();
  WiFi.end();
  radioMode = RadioMode::Idle;
  webAddress[0] = 0;
  wifiState = WL_IDLE_STATUS;
  ntpState = wifiEnabled ? "waiting_wifi" : "wifi_off";
}

static void startSetup() {
  wifiState = setupSsid[0] ? WiFi.beginAP(setupSsid,clockPassword()) : WL_AP_FAILED;
  if (wifiState != WL_AP_LISTENING) {
    ntpState = "setup_failed";
    queueRadio(RadioAction::Setup,60000);
    return;
  }
  setAddress(webAddress,WiFi.localIP());
  if (!strcmp(webAddress,"0.0.0.0")) {
    webAddress[0] = 0;
    queueRadio(RadioAction::Setup,60000);
    return;
  }
  setupStarted = millis();
  lastWebRequest = setupStarted;
  radioMode = RadioMode::Setup;
}

static void processRadioAction(RadioAction action) {
  resetRadio();
  if (action == RadioAction::Stop) {
    if (!setModemMode(0)) queueRadio(RadioAction::Stop,5000);
    return;
  }
  if (action == RadioAction::Setup || (action == RadioAction::Saved && !settings.ssid[0])) {
    startSetup();
    return;
  }
  homeAddress[0] = 0;
  if (hostname[0]) WiFi.setHostname(hostname);
  WiFi.setTimeout(1000);
  const char *ssid = action == RadioAction::Trial ? trial.ssid : settings.ssid;
  const char *password = action == RadioAction::Trial ? trial.password : settings.password;
  wifiState = password[0] ? WiFi.begin(ssid,password) : WiFi.begin(ssid);
  radioMode = RadioMode::Connecting;
  joinStarted = millis();
  ntpState = "connecting";
}

static void networkTick(uint32_t now) {
  if (radioAction != RadioAction::None && int32_t(now-radioActionAt) >= 0 &&
      (radioAction == RadioAction::Stop || (!calActive && !testActive && !chordTracking))) {
    RadioAction action = radioAction;
    radioAction = RadioAction::None;
    processRadioAction(action);
    now = millis();
  }
  if (!wifiEnabled || radioAction != RadioAction::None || uint32_t(now-lastNetwork) < 250) return;
  lastNetwork = now;
  if (radioMode == RadioMode::Setup) {
    if (!setupRequested && settings.ssid[0] && uint32_t(now-setupStarted) >= AP_RETRY_INTERVAL &&
        uint32_t(now-lastWebRequest) >= 30000) queueRadio(RadioAction::Saved);
    return;
  }
  if (radioMode != RadioMode::Connecting && radioMode != RadioMode::Station) return;
  wifiState = WiFi.status();

  if (radioMode == RadioMode::Connecting) {
    IPAddress address = wifiState == WL_CONNECTED ? WiFi.localIP() : IPAddress(0,0,0,0);
    if (!(address == IPAddress(0,0,0,0))) {
      setAddress(homeAddress,address);
      bool returnToSetup = trial.returnToSetup;
      if (trial.ssid[0]) {
        memcpy(settings.ssid,trial.ssid,sizeof(settings.ssid));
        memcpy(settings.password,trial.password,sizeof(settings.password));
        saveSettings();
        manualOverride = false;
        trial = {};
      }
      if (returnToSetup) {
        // Give the setup browser the DHCP address before the final handoff.
        setupRequested = true;
        queueRadio(RadioAction::Setup);
      } else {
        radioMode = RadioMode::Station;
        lastAddressCheck = now;
        strcpy(webAddress,homeAddress);
      }
    } else if (uint32_t(now-joinStarted) >= JOIN_TIMEOUT) {
      bool wasTrial = trial.ssid[0];
      bool returnToSetup = trial.returnToSetup;
      trial = {};
      joinFailed = true;
      setupRequested = returnToSetup;
      // A failed USB trial restores the previous network when possible.
      queueRadio(wasTrial && !returnToSetup && settings.ssid[0] ? RadioAction::Saved : RadioAction::Setup);
    }
    return;
  }

  if (wifiState != WL_CONNECTED) {
    closeClockWeb();
    stopNtpSocket();
    webAddress[0] = homeAddress[0] = 0;
    radioMode = RadioMode::Connecting;
    joinStarted = now;
    if (!calActive && !testActive) queueRadio(RadioAction::Saved);
  } else if (uint32_t(now-lastAddressCheck) >= 30000) {
    lastAddressCheck = now;
    IPAddress address = WiFi.localIP();
    if (address == IPAddress(0,0,0,0)) {
      closeClockWeb();
      stopNtpSocket();
      webAddress[0] = homeAddress[0] = 0;
      radioMode = RadioMode::Connecting;
      joinStarted = now;
      return;
    }
    setAddress(homeAddress,address);
    if (strcmp(webAddress,homeAddress)) {
      closeClockWeb();
      strcpy(webAddress,homeAddress);
    }
  }
}

static void printWifiScan(Print &reply, bool web) {
  if (!web && radioMode != RadioMode::Setup) {
    closeClockWeb();
    stopNtpSocket();
    WiFi.disconnect();
    radioMode = RadioMode::Idle;
    wifiState = WL_IDLE_STATUS;
    webAddress[0] = homeAddress[0] = 0;
    queueRadio(RadioAction::Saved);
  }
  int count = WiFi.scanNetworks();
  // The modem may enable the station interface temporarily to scan in SoftAP.
  if (radioMode == RadioMode::Setup) setModemMode(2);
  if (count < 0) { error(reply,F("wifi_scan_failed")); return; }
  reply.print(F("OK {\"networks\":["));
  for (int i = 0; i < count && i < 32; ++i) {
    if (i) reply.print(F(","));
    reply.print(F("{\"ssid_hex\":\""));
    const char *ssid = WiFi.SSID(i);
    for (uint8_t j = 0; ssid && ssid[j] && j < 32; ++j) {
      const char *hex = "0123456789abcdef";
      uint8_t c = uint8_t(ssid[j]);
      reply.print(hex[c>>4]); reply.print(hex[c&15]);
    }
    reply.print(F("\",\"rssi\":")); reply.print(WiFi.RSSI(i));
    reply.print(F(",\"open\":")); reply.print(WiFi.encryptionType(i) == ENC_TYPE_NONE ? F("true") : F("false"));
    reply.print(F("}"));
  }
  reply.println(F("]}"));
}

static bool wifiCommand(Print &reply, const char *cmd, const char *a, const char *b, const char *extra, bool web) {
  long enable;
  uint32_t delayMs = web ? 350 : 0;
  if (!strcmp(cmd,"WIFI_ENABLE") && !b && number(a,0,1,enable)) {
    if (web && enable) { error(reply,F("enable_wifi_over_usb")); return true; }
    if (wifiEnabled != bool(enable)) {
      EEPROM.update(WIFI_ENABLED_BYTE,enable ? 0 : WIFI_OFF_MARKER);
      wifiEnabled = enable;
      trial = {};
      joinFailed = setupRequested = false;
      homeAddress[0] = 0;
      queueRadio(enable ? RadioAction::Saved : RadioAction::Stop,delayMs);
    }
    ok(reply);
    return true;
  }
  if (!strcmp(cmd,"WIFI_PAIR") && !a) {
    if (web) { error(reply,F("pair_over_usb")); return true; }
    if (!wifiIdentity.key[0]) { error(reply,F("wifi_key_unavailable")); return true; }
    reply.print(F("OK {\"setup_ssid\":\"")); reply.print(setupSsid);
    reply.print(F("\",\"setup_key\":\"")); reply.print(clockPassword());
    reply.println(F("\"}"));
    return true;
  }
  if (!strcmp(cmd,"WIFI_CLEAR") && !a) {
    trial = {};
    if (settings.ssid[0]) {
      memset(settings.ssid,0,sizeof(settings.ssid));
      memset(settings.password,0,sizeof(settings.password));
      saveSettings();
    }
    joinFailed = setupRequested = false;
    homeAddress[0] = 0;
    if (wifiEnabled && radioMode != RadioMode::Setup) queueRadio(RadioAction::Setup,delayMs);
    else if (wifiEnabled) radioAction = RadioAction::None;
    ok(reply);
    return true;
  }
  bool scan = !strcmp(cmd,"WIFI_SCAN") && !a;
  bool setup = !strcmp(cmd,"WIFI_SETUP") && !a;
  bool home = !strcmp(cmd,"WIFI_HOME") && !a;
  bool sync = !strcmp(cmd,"SYNC") && !a;
  bool join = !strcmp(cmd,"WIFI") && a && b && !extra;
  if (!scan && !setup && !home && !sync && !join) return false;
  if (!wifiEnabled) { error(reply,F("wifi_disabled")); return true; }
  if (sync) {
    manualOverride = false;
    ntpWaiting = false;
    ntpDue = true;
    ok(reply);
    return true;
  }
  if (calActive || testActive) { error(reply,F("finish_meter_test_first")); return true; }
  if (trial.ssid[0] || radioMode == RadioMode::Connecting) { error(reply,F("wifi_join_in_progress")); return true; }
  if (scan) {
    printWifiScan(reply,web);
    return true;
  }
  if (setup || home) {
    if (home && !settings.ssid[0]) { error(reply,F("no_saved_network")); return true; }
    setupRequested = setup;
    if (home) joinFailed = false;
    if ((setup && radioMode != RadioMode::Setup) || (home && radioMode != RadioMode::Station))
      queueRadio(setup ? RadioAction::Setup : RadioAction::Saved,delayMs);
    ok(reply);
    return true;
  }
  if (web && radioMode != RadioMode::Setup) { error(reply,F("join_from_setup_network")); return true; }
  NetworkTrial candidate = {};
  if (!decodeHex(a,candidate.ssid,sizeof(candidate.ssid)) || !candidate.ssid[0] ||
      !decodeHex(b,candidate.password,sizeof(candidate.password))) {
    error(reply,F("wifi_credentials")); return true;
  }
  size_t length = strlen(candidate.password);
  if ((length && length < 8) || (length == 64 && !wifiHex(candidate.password,length))) {
    error(reply,F("wifi_credentials")); return true;
  }
  candidate.returnToSetup = web;
  trial = candidate;
  joinFailed = false;
  homeAddress[0] = 0;
  queueRadio(RadioAction::Trial,delayMs);
  ok(reply);
  return true;
}
