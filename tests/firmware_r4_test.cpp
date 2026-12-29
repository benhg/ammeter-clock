#include <cassert>
#include <iostream>
#include "Arduino.h"
#include "Wire.h"
#include "EEPROM.h"
uint32_t fakeNow=0;int pins[4]={HIGH,HIGH,HIGH,HIGH};SerialMock Serial;WireMock Wire;EEPROMMock EEPROM;
#define ARDUINO_UNOR4_WIFI
#include "../firmware/AmmeterClock/AmmeterClock.ino"
void send(const std::string&s){Serial.output.clear();Serial.input=s+"\n";while(Serial.available())readCommands();}
void testTimeAndNtp(){
 setup();send("WIFI_SCAN");assert(WiFi.scannedDisconnected);assert(Serial.output.find("5465737420224e6574776f726b22")!=std::string::npos);assert(Serial.output.find("\"open\":true")!=std::string::npos);WiFi.scanCount=-1;send("WIFI_SCAN");assert(Serial.output=="ERR wifi_scan_failed\n");WiFi.scanCount=2;strcpy(settings.ssid,"test");send("TIME 1793215800");send("SECONDS 1");send("OUTPUT 1");
 auto writes=EEPROM.writes;auto epoch=utcEpoch;auto hour=settings.hourScale;auto minute=settings.minuteScale;
 // Slightly staggered physical press: grace period suppresses individual changes.
 pins[2]=LOW;loop();fakeNow+=40;loop();pins[3]=LOW;fakeNow+=60;loop();
 assert(chordTracking&&manualOverride);fakeNow+=2999;loop();assert(manualOverride);
 fakeNow+=1;loop();assert(!manualOverride&&ntpDue&&chordFired);
 assert(EEPROM.writes==writes&&settings.hourScale==hour&&settings.minuteScale==minute);
 assert(utcEpoch==epoch+3);pins[2]=HIGH;pins[3]=HIGH;fakeNow+=50;loop();
 fakeNow+=250;loop();assert(ntpWaiting&&udp.sends==1);
 // Accept a matching NTP reply and route the seconds fraction to DAC B.
 udp.incoming.assign(48,0);udp.incoming[0]=0x24;udp.incoming[1]=1;
 memcpy(udp.incoming.data()+24,ntpCookie,8);
 uint32_t expected=dateEpoch(2026,11,10)+12*3600+34*60+45;
 uint32_t n=expected+2208988800UL;
 for(int i=0;i<4;++i)udp.incoming[40+i]=(n>>(24-8*i))&255;
 fakeNow+=250;loop();assert(utcEpoch==expected&&!manualOverride&&!ntpWaiting);
 assert(std::string(timeSource)=="ntp");
 auto packet=Wire.writes.back();uint16_t code=((packet[2]&15)<<8)|packet[3];
 assert(packet[1]==0x42&&code==settings.secondScale*45/60);
 // A failed send retries after five seconds without losing the valid clock.
 udp.sendOK=false;ntpDue=true;fakeNow+=250;loop();
 assert(!ntpWaiting&&std::string(ntpState)=="end_packet_failed"&&timeValid);
 auto failedSends=udp.sends;fakeNow+=4750;loop();assert(udp.sends==failedSends);
 udp.sendOK=true;fakeNow+=250;loop();assert(ntpWaiting&&udp.sends==failedSends+1);
 // Wizard suspends network; cancellation restores original network mode.
 send("CAL BEGIN 1");auto sends=udp.sends;fakeNow+=1000;loop();assert(udp.sends==sends);fakeNow+=600000;loop();
 assert(!calActive&&calExpired); // inactivity deadline zeros outputs, then network resumes
 assert(Wire.writes.back()[3]==0);
 assert(EEPROM.writes==writes);std::cout<<"PASS: R4 button chord, NTP reply, seconds DAC and calibration timeout\n";
}

void advance(uint32_t elapsed) {
 fakeNow += elapsed;
 loop();
}

std::string http(const std::string &method, const std::string &path, const std::string &body = {},
                 const std::string &key = {}, const std::string &origin = "same",
                 const std::string &host = "same", bool clockHeader = true) {
 auto connection = std::make_shared<MockConnection>();
 std::string address = host == "same" ? webAddress : host;
 connection->incoming = method+" "+path+" HTTP/1.1\r\nHost: "+address+"\r\n";
 if (method == "POST") {
  if (origin != "absent") connection->incoming += "Origin: "+(origin == "same" ? "http://"+address : origin)+"\r\n";
  if (clockHeader) connection->incoming += "X-Clock-Request: 1\r\n";
  connection->incoming += "X-Clock-Key: "+key+"\r\nContent-Type: text/plain\r\nContent-Length: "+
                         std::to_string(body.size())+"\r\n";
 }
 connection->incoming += "\r\n"+body;
 waitingConnection = connection;
 for (int i = 0; connection->open && i < 100; ++i) advance(35);
 assert(!connection->open);
 return connection->outgoing;
}

std::string post(const std::string &body, const std::string &key = {}) {
 return http("POST","/command",body,key);
}

void testWebSetupAndRecovery() {
 const auto previousHour = settings.hourScale;
 send("WIFI_CLEAR");
 advance(100);
 assert(radioMode == RadioMode::Setup && WiFi.mode == 2 && clockServer);
 assert(WiFi.apName == setupSsid && WiFi.apPassword.size() == SETUP_KEY_LENGTH);
 std::string key = WiFi.apPassword;
 send("WIFI_PAIR");
 assert(Serial.output.find(key) != std::string::npos);
 send("STATUS");
 assert(Serial.output.find(key) == std::string::npos);

 auto page = http("GET","/");
 assert(page.find("HTTP/1.1 200 OK") == 0);
 assert(page.find("Ammeter Clock Settings") != std::string::npos);
 assert(page.find("<select id=\"zone\">") != std::string::npos);
 assert(page.find("Asia/Kathmandu") != std::string::npos && page.find("Pacific/Chatham") != std::string::npos);
 assert(page.find("</html>") != std::string::npos);
 assert(page.find("until you re-enable Wi-Fi with the USB setup tool") != std::string::npos);
 assert(page.find(key) == std::string::npos);
 assert(post("WIFI_PAIR").find("pair_over_usb") != std::string::npos);
 assert(post("WIFI_ENABLE 1").find("enable_wifi_over_usb") != std::string::npos);
 assert(http("POST","/command","OUTPUT 0","","http://invalid.example").find("HTTP/1.1 403") == 0);
 assert(http("POST","/command","OUTPUT 0","","absent").find("HTTP/1.1 403") == 0);
 assert(http("POST","/command","OUTPUT 0","","same","invalid.example").find("HTTP/1.1 403") == 0);
 assert(http("POST","/command","OUTPUT 0","","same","same",false).find("HTTP/1.1 403") == 0);
 assert(settings.enabled);

 assert(post("TIME 1793215800").find("HTTP/1.1 200") == 0);
 assert(std::string(timeSource) == "web" && manualOverride);
 assert(post("CAL BEGIN 1").find("HTTP/1.1 200") == 0);
 assert(post("CAL TARGET 12 30 30").find("HTTP/1.1 200") == 0);
 assert(post("CAL SCALE 3700 3800 3900").find("HTTP/1.1 200") == 0);
 assert(post("CAL SWEEP 5").find("HTTP/1.1 200") == 0 && testActive);
 assert(post("WIFI_SCAN").find("finish_meter_test_first") != std::string::npos);
 assert(post("CAL CANCEL").find("HTTP/1.1 200") == 0 && !calActive && !testActive);
 assert(settings.hourScale == previousHour);
 assert(post("WIFI_SCAN").find("5465737420224e6574776f726b22") != std::string::npos);
 assert(radioMode == RadioMode::Setup && WiFi.mode == 2);

 auto zone = http("POST","/timezone","BEGIN 4574632f555443 1704067200 1893456000 0\nADD 1793215800 60\nSAVE");
 assert(zone.find("HTTP/1.1 200") == 0 && std::string(TimeZoneStore::current.name) == "Etc/UTC");
 auto broken = http("POST","/timezone","BEGIN 555443 1704067200 1893456000 0\nADD 1704067200 60\nSAVE");
 assert(broken.find("invalid_timezone_command") != std::string::npos);
 assert(std::string(TimeZoneStore::current.name) == "Etc/UTC" && TimeZoneStore::pending < 0);

 auto writes = EEPROM.writes;
 WiFi.stationSucceeds = false;
 assert(post("WIFI 4261644e6574776f726b 70617373776f7264").find("HTTP/1.1 200") == 0);
 advance(350);
 assert(radioMode == RadioMode::Connecting);
 advance(JOIN_TIMEOUT+250);
 advance(50);
 assert(radioMode == RadioMode::Setup && joinFailed && !trial.ssid[0] && !settings.ssid[0]);
 assert(EEPROM.writes == writes && post("STATUS").find("\"wifi_join_failed\":true") != std::string::npos);

 WiFi.stationSucceeds = true;
 WiFi.hasIP = false;
 assert(post("WIFI 486f6d65 7465737470617373").find("HTTP/1.1 200") == 0);
 advance(350);
 assert(radioMode == RadioMode::Connecting && !settings.ssid[0]);
 WiFi.hasIP = true;
 advance(250);
 advance(50);
 assert(radioMode == RadioMode::Setup && !joinFailed && !manualOverride);
 assert(std::string(settings.ssid) == "Home" && std::string(homeAddress) == "10.0.0.223");
 std::string status = post("STATUS");
 assert(status.find("10.0.0.223") != std::string::npos && status.find("testpass") == std::string::npos);
 assert(status.find("7465737470617373") == std::string::npos && status.find(key) == std::string::npos);
 assert(post("WIFI_HOME").find("HTTP/1.1 200") == 0);
 advance(350);
 advance(250);
 assert(radioMode == RadioMode::Station && WiFi.mode == 1);
 assert(post("OUTPUT 0").find("HTTP/1.1 401") == 0 && settings.enabled);
 assert(post("OUTPUT 0", "bad key").find("HTTP/1.1 401") == 0 && settings.enabled);
 assert(post("WIFI 4e6577 -",key).find("join_from_setup_network") != std::string::npos);
 assert(post("OUTPUT 0", key).find("HTTP/1.1 200") == 0 && !settings.enabled);
 send("OUTPUT 1");
 assert(post("STATUS",key).find("\"enabled\":true") != std::string::npos);

 // A failed USB change keeps the working network's credentials.
 send("WIFI 57726f6e67 70617373776f7264");
 WiFi.stationSucceeds = false;
 advance(50);
 advance(JOIN_TIMEOUT+250);
 WiFi.stationSucceeds = true;
 advance(250);
 assert(radioMode == RadioMode::Station && WiFi.stationName == "Home");
 assert(std::string(settings.ssid) == "Home" && joinFailed);

 assert(post("WIFI_ENABLE 0",key).find("HTTP/1.1 200") == 0);
 advance(350);
 assert(!wifiEnabled && WiFi.mode == 0 && !clockServer && !udpReady);
 const auto apStarts = WiFi.apStarts, stationStarts = WiFi.stationStarts, sends = udp.sends;
 send("WIFI_SCAN");
 assert(Serial.output == "ERR wifi_disabled\n");
 send("SYNC");
 assert(Serial.output == "ERR wifi_disabled\n");
 send("TIME 1793215800");
 assert(std::string(timeSource) == "usb");
 send("STATUS");
 assert(Serial.output.find("\"wifi_enabled\":false") != std::string::npos);
 assert(Serial.output.find("\"wifi_connected\":false") != std::string::npos);
 wifiEnabled = true;
 setup(); // reload the real EEPROM settings, like a reset
 advance(50);
 advance(AP_RETRY_INTERVAL+250);
 assert(!wifiEnabled && WiFi.mode == 0 && !clockServer);
 assert(WiFi.apStarts == apStarts && WiFi.stationStarts == stationStarts && udp.sends == sends);
 assert(std::string(wifiIdentity.key) == key);
 assert(std::string(settings.ssid) == "Home" && settings.hourScale == previousHour);
 send("WIFI_ENABLE 1");
 advance(250);
 assert(wifiEnabled && radioMode == RadioMode::Station && WiFi.stationStarts == stationStarts+1);
 assert(post("STATUS",key).find("HTTP/1.1 200") == 0);
 send("WIFI_ENABLE 0");
 advance(50);
 assert(!wifiEnabled && WiFi.mode == 0);
 send("WIFI_CLEAR");
 send("WIFI_ENABLE 1");
 advance(100);
 assert(wifiEnabled && radioMode == RadioMode::Setup && !settings.ssid[0]);
 std::cout << "PASS: protected setup AP, shared web commands, DHCP handoff, join rollback and persistent USB-only mode\n";
}

void testClockPassword() {
 assert(radioMode == RadioMode::Setup);
 std::string original = clockPassword();
 const std::string updated = "Clock test key: 49!";
 const std::vector<uint8_t> saved(EEPROM.data,EEPROM.data+ClockPassword::BASE);
 auto change = [](const std::string &password,const std::string &current = {}) {
  return http("POST","/password",password,current);
 };
 assert(change(updated).find("HTTP/1.1 401") == 0);
 assert(change(updated,"wrong current key").find("HTTP/1.1 401") == 0);
 assert(change("short",original).find("clock_password_format") != std::string::npos);
 assert(change("bad,delimiter",original).find("clock_password_format") != std::string::npos);
 assert(change("trailing space ",original).find("clock_password_format") != std::string::npos);
 assert(std::string(clockPassword()) == original && ClockPassword::active < 0);
 auto starts = WiFi.apStarts;
 assert(change(updated,original).find("HTTP/1.1 200") == 0);
 advance(150);
 assert(WiFi.apStarts == starts+1 && WiFi.apPassword == updated);
 assert(change("another test key",original).find("HTTP/1.1 401") == 0);
 send("WIFI_PAIR");
 assert(Serial.output.find(updated) != std::string::npos);
 assert(post("STATUS").find(updated) == std::string::npos);
 assert(std::equal(saved.begin(),saved.end(),EEPROM.data));
 setup();
 advance(250);
 assert(WiFi.apPassword == updated && std::string(clockPassword()) == updated);

 // An incomplete write to the next slot must leave the active credential valid.
 auto incomplete = ClockPassword::current;
 ++incomplete.sequence;
 incomplete.password[0] = 'Z';
 EEPROM.put(ClockPassword::address(1),incomplete);
 ClockPassword::load();
 assert(std::string(clockPassword()) == updated && ClockPassword::active == 0);
 send("WIFI 486f6d65 -");
 advance(250);
 assert(radioMode == RadioMode::Station);
 assert(post("STATUS",original).find("HTTP/1.1 401") == 0);
 assert(post("STATUS",updated).find("HTTP/1.1 200") == 0);
 const auto stationStarts = WiFi.stationStarts;
 assert(change(original,updated).find("HTTP/1.1 200") == 0);
 advance(350);
 assert(radioMode == RadioMode::Station && WiFi.stationStarts == stationStarts);
 assert(post("STATUS",updated).find("HTTP/1.1 401") == 0);
 assert(post("STATUS",original).find("HTTP/1.1 200") == 0);
 setup();
 advance(250);
 assert(std::string(clockPassword()) == original && std::string(settings.ssid) == "Home");
 std::cout << "PASS: password validation, authorization, AP restart, LAN re-authentication and interrupted-write recovery\n";
}

void testSecondsCalibration() {
 const std::string key = clockPassword();
 send("SECONDS 0");
 auto original = settings;
 assert(post("CAL BEGIN 1",key).find("HTTP/1.1 200") == 0);
 assert(post("CAL TARGET 12 30 30",key).find("HTTP/1.1 200") == 0);
 assert(post("CAL SCALE "+std::to_string(original.hourScale)+" "+std::to_string(original.minuteScale)+" 3900",key)
        .find("HTTP/1.1 200") == 0);
 send("STATUS");
 assert(Serial.output.find("\"draft_second\":3900") != std::string::npos);
 send("CAL TARGET 6 15 45");
 auto packet = Wire.writes.back();
 assert(packet[1] == 0x42 && ((packet[2]&15)<<8 | packet[3]) == 3900*45/60);
 send("CAL CANCEL");
 assert(!settings.secondsEnabled && settings.secondScale == original.secondScale);
 send("CAL BEGIN 1");
 send("CAL SCALE "+std::to_string(original.hourScale)+" "+std::to_string(original.minuteScale)+" 3900");
 assert(post("CAL SWEEP 5",key).find("HTTP/1.1 200") == 0 && testActive);
 assert(post("CAL SAVE",key).find("HTTP/1.1 200") == 0);
 setup();
 assert(settings.secondsEnabled && settings.secondScale == 3900);
 assert(settings.hourScale == original.hourScale && settings.minuteScale == original.minuteScale);
 std::cout << "PASS: shared USB/HTTP seconds calibration, DAC target, sweep, cancel and persisted save\n";
}

int main() {
 testTimeAndNtp();
 testWebSetupAndRecovery();
 testClockPassword();
 testSecondsCalibration();
}
