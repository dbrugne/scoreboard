#include "storage.h"

#include <Preferences.h>

namespace storage {

namespace {

constexpr char kKey[] = "actions";
Preferences prefs;

}  // namespace

void begin() { prefs.begin("match"); }

void load(sb::Match& match) {
  uint8_t image[sb::Match::kCapacity];
  match.load(image, prefs.getBytes(kKey, image, sizeof(image)));
}

void save(const sb::Match& match) {
  // NVS rejects empty blobs: an empty match is the absence of the key.
  if (match.size() == 0) {
    prefs.remove(kKey);
  } else {
    prefs.putBytes(kKey, match.data(), match.size());
  }
}

}  // namespace storage
