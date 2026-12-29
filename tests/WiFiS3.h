#pragma once
#include <array>
#include <memory>
struct IPAddress {
 std::array<unsigned char,4> octets{};
 IPAddress()=default;
 IPAddress(int a,int b,int c,int d):octets{(unsigned char)a,(unsigned char)b,(unsigned char)c,(unsigned char)d}{}
 bool operator==(const IPAddress& other)const{return octets==other.octets;}
 unsigned char operator[](size_t i) const {return octets[i];}
};
constexpr int WL_IDLE_STATUS=0,WL_CONNECTED=3,WL_AP_LISTENING=7,WL_AP_FAILED=9;
constexpr int ENC_TYPE_NONE=5;
struct WiFiMock {
 int scanCount=2,disconnects=0,stationStarts=0,apStarts=0,mode=0;
 bool scannedDisconnected=false,stationSucceeds=true,hasIP=true;
 std::string stationName,apName,apPassword;
 int scanNetworks(){scannedDisconnected=state!=WL_CONNECTED;return scanCount;}
 const char* SSID(int i){return i==0?"Test \"Network\"":"Open network";}
 int RSSI(int i){return -40-i*20;}
 int encryptionType(int i){return i?ENC_TYPE_NONE:2;}
 int state=WL_IDLE_STATUS;
 const char* firmwareVersion(){return "0.6.1";}
 IPAddress localIP(){return mode==2 ? IPAddress(192,168,4,1) : hasIP ? IPAddress(10,0,0,223) : IPAddress();}
 int status(){return state;}
 void setTimeout(int){}
 void setHostname(const char*){}
 bool setMode(int next){mode=next;return true;}
 int begin(const char *ssid,const char* = nullptr){
   ++stationStarts;mode=1;stationName=ssid;
   return state=stationSucceeds ? WL_CONNECTED : WL_IDLE_STATUS;
 }
 int beginAP(const char *ssid,const char *password){
   ++apStarts;mode=2;apName=ssid;apPassword=password;return state=WL_AP_LISTENING;
 }
 void disconnect(){++disconnects;state=WL_IDLE_STATUS;}
 void end(){disconnect();}
};
inline WiFiMock WiFi;
inline long random(long maximum){static long value=0;return ++value%maximum;}
inline long random(long lo,long){return lo;}

struct MockConnection {
 std::string incoming,outgoing;
 bool open=true;
};
struct WiFiClient {
 std::shared_ptr<MockConnection> socket;
 explicit operator bool()const{return socket && socket->open;}
 void stop(){socket->open=false;}
 int available()const{return socket->incoming.size();}
 int read(uint8_t *data,size_t length){
   size_t count=socket->incoming.copy(reinterpret_cast<char*>(data),length);
   socket->incoming.erase(0,count);
   return count;
 }
 size_t write(const uint8_t *data,size_t count){
   socket->outgoing.append(reinterpret_cast<const char*>(data),count);
   return count;
 }
};
inline std::shared_ptr<MockConnection> waitingConnection;
struct WiFiServer {
 bool listening=false;
 explicit WiFiServer(int){}
 explicit operator bool()const{return listening;}
 void begin(){listening=true;}
 void end(){listening=false;}
 WiFiClient accept(){WiFiClient client{waitingConnection};waitingConnection.reset();return client;}
};
