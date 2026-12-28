// Saves several values so that a power cut can't leave only some of them saved. Positions
// are many values that belong together: with a new position but an old origin, zero is wrong.
//
// Use it like Preferences. end() first saves all changes in one record, which the flash
// storage does completely or not at all. Then it saves each value under its own key, as
// before, and removes the record. If the power fails on the way, finishSavedChanges() saves
// the rest from the record at the next start. Older firmware can still read the values.
#pragma once
#include <Preferences.h>

const char SAVED_CHANGES_KEY[] = "changes"; // Not used by anything else in the namespace.
const int SAVED_CHANGES_MAX = 64;
const int32_t SAVED_CHANGES_VERSION = 1;

struct SavedChange {
  char key[16]; // The longest that Preferences takes, with the end.
  char type;    // l, i, b or f
  char unused[3];
  int32_t value; // The bits of a float.
};

struct SavedChangesRecord {
  int32_t version;
  SavedChange changes[SAVED_CHANGES_MAX];
};

SavedChangesRecord savedChanges;    // Not saved yet, also after a failed try.
int savedChangesCount = 0;
bool savedChangesRecorded = false;  // There may be a record in the flash.

bool saveChange(Preferences& pref, const SavedChange& c) {
  if (c.type == 'l') return pref.putLong(c.key, c.value) != 0;
  if (c.type == 'i') return pref.putInt(c.key, c.value) != 0;
  if (c.type == 'b') return pref.putBool(c.key, c.value != 0) != 0;
  float value;
  memcpy(&value, &c.value, sizeof(value));
  return pref.putFloat(c.key, value) != 0;
}

// What can't be saved stays for the next time.
bool saveChanges(Preferences& pref) {
  for (int i = 0; i < savedChangesCount; i++) {
    if (!saveChange(pref, savedChanges.changes[i])) return false;
  }
  savedChangesCount = 0;
  // If this fails, the record only repeats what is saved. The next one replaces it.
  if (savedChangesRecorded) savedChangesRecorded = !pref.remove(SAVED_CHANGES_KEY);
  return true;
}

// Call at the start, before reading the values.
void finishSavedChanges(Preferences& pref) {
  if (!pref.isKey(SAVED_CHANGES_KEY)) return;
  savedChangesRecorded = true;
  size_t size = pref.getBytesLength(SAVED_CHANGES_KEY);
  const size_t first = offsetof(SavedChangesRecord, changes);
  if (size < first || size > sizeof(savedChanges) || (size - first) % sizeof(SavedChange) != 0 ||
      pref.getBytes(SAVED_CHANGES_KEY, &savedChanges, size) != size || savedChanges.version != SAVED_CHANGES_VERSION) {
    savedChangesRecorded = !pref.remove(SAVED_CHANGES_KEY);
    return;
  }
  savedChangesCount = (size - first) / sizeof(SavedChange);
  saveChanges(pref);
}

class SavedChanges {
public:
  void begin(const char* name) { pref.begin(name); }
  void putLong(const char* key, long value) { add(key, 'l', value); }
  void putInt(const char* key, int value) { add(key, 'i', value); }
  void putBool(const char* key, bool value) { add(key, 'b', value); }
  void putFloat(const char* key, float value) {
    int32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    add(key, 'f', bits);
  }

  void end() {
    bool good = true;
    // One value needs no record, unless there is an older one that would undo it.
    if (savedChangesCount > 1 || (savedChangesCount == 1 && savedChangesRecorded)) {
      savedChanges.version = SAVED_CHANGES_VERSION;
      size_t size = offsetof(SavedChangesRecord, changes) + savedChangesCount * sizeof(SavedChange);
      good = pref.putBytes(SAVED_CHANGES_KEY, &savedChanges, size) == size;
      if (good) savedChangesRecorded = true;
    }
    if (good) saveChanges(pref);
    pref.end();
  }

  // Some changes couldn't be saved yet. The next begin() and end() try again.
  static bool failed() { return savedChangesCount > 0; }

private:
  Preferences pref;

  void add(const char* key, char type, int32_t value) {
    int i = 0;
    while (i < savedChangesCount && strcmp(savedChanges.changes[i].key, key) != 0) i++;
    if (i == SAVED_CHANGES_MAX) return;
    SavedChange& c = savedChanges.changes[i];
    c = {};
    strncpy(c.key, key, sizeof(c.key) - 1);
    c.type = type;
    c.value = value;
    if (i == savedChangesCount) savedChangesCount++;
  }
};
