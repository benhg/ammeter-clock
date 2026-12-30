#pragma once
#include <cstring>
struct EEPROMMock {
  unsigned char data[8192] = {};
  uint16_t capacity=sizeof(data);
  unsigned putWrites=0;
  uint16_t length() const {return capacity;}
  template<typename T> void put(int address,const T &value){
    if(memcmp(data+address,&value,sizeof(T))!=0){memcpy(data+address,&value,sizeof(T));++writes;++putWrites;}
  }
  unsigned writes = 0;
  template<typename T> void get(int address, T &value) { memcpy(&value,data+address,sizeof(T)); }
  void update(int address, unsigned char value) { if(data[address]!=value) {data[address]=value; ++writes;} }
};
extern EEPROMMock EEPROM;
