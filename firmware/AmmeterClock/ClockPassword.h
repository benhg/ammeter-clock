#pragma once

namespace ClockPassword {
// Use separate R4 data-flash erase blocks, above all legacy settings.
constexpr int BASE = 1024, SLOT_SIZE = 1024, MAX_LENGTH = 63;
constexpr uint32_t MAGIC = 0x43505731UL;
struct __attribute__((packed)) Record {
  uint32_t magic, sequence;
  char password[MAX_LENGTH+1];
  uint16_t crc;
};
static_assert(BASE >= TimeZoneStore::BASE + 2*TimeZoneStore::BANK_SIZE &&
              sizeof(Record) <= SLOT_SIZE, "Clock password EEPROM overlap");
#ifdef FLASH_BLOCK_SIZE
static_assert(SLOT_SIZE == FLASH_BLOCK_SIZE, "Clock password slots must be in separate erase blocks");
#endif
Record current = {};
int8_t active = -1;

inline bool acceptable(const char *password) {
  size_t length = strlen(password);
  if (length < 8 || length > MAX_LENGTH || password[0] == ' ' || password[length-1] == ' ')
    return false;
  // These delimiters are interpreted by the WiFiS3 module's command parser.
  for (size_t i = 0; i < length; ++i)
    if (password[i] < 32 || password[i] > 126 || strchr(",\"\\",password[i])) return false;
  return true;
}

inline uint16_t checksum(const Record &record) {
  uint16_t crc = 0xffff;
  const auto *bytes = reinterpret_cast<const uint8_t*>(&record);
  for (size_t i = 0; i < offsetof(Record,crc); ++i) TimeZoneStore::crcByte(crc,bytes[i]);
  return crc;
}

inline bool valid(const Record &record) {
  return record.magic == MAGIC && !record.password[MAX_LENGTH] &&
         record.crc == checksum(record) && acceptable(record.password);
}

inline int address(uint8_t slot) { return BASE + slot*SLOT_SIZE; }
inline bool fits() { return EEPROM.length() >= address(1) + int(sizeof(Record)); }

inline void load() {
  active = -1;
  current = {};
  if (!fits()) return;
  for (uint8_t slot = 0; slot < 2; ++slot) {
    Record record;
    EEPROM.get(address(slot),record);
    if (valid(record) && (active < 0 || int32_t(record.sequence-current.sequence) > 0)) {
      current = record;
      active = slot;
    }
  }
}

inline bool save(const char *password) {
  if (!fits() || !acceptable(password)) return false;
  Record next = {};
  next.magic = MAGIC;
  next.sequence = current.sequence+1;
  strcpy(next.password,password);
  next.crc = checksum(next);
  uint8_t slot = active == 0 ? 1 : 0;
  EEPROM.put(address(slot),next);
  Record written;
  EEPROM.get(address(slot),written);
  if (!valid(written) || memcmp(&next,&written,sizeof(next))) return false;
  current = next;
  active = slot;
  return true;
}
}
