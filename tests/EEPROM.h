#pragma once
#include <cstring>
struct EEPROMMock {
  unsigned char data[8192] = {};
  unsigned writes = 0;
  int length() const { return sizeof(data); }
  template<typename T> void get(int address, T &value) { memcpy(&value,data+address,sizeof(T)); }
  void update(int address, unsigned char value) { if(data[address]!=value) {data[address]=value; ++writes;} }
  template<typename T> void put(int address, const T &value) {
    const auto *bytes = reinterpret_cast<const unsigned char*>(&value);
    for (size_t i = 0; i < sizeof(T); ++i) update(address+i,bytes[i]);
  }
};
extern EEPROMMock EEPROM;
