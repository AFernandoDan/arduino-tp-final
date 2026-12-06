#include <Preferences.h>
#include "record.h"

int loadRecord() {
  Preferences storage;
  int record = 0;
  if (storage.begin("arkanoid", true)) {
    record = storage.getInt("record", 0);
    storage.end();
    if (record < 0) record = 0;
  }
  return record;
}

void saveRecord(int record) {
  Preferences storage;
  if (storage.begin("arkanoid", false)) {
    storage.putInt("record", record);
    storage.end();
  }
}
