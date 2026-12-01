#pragma once

#include "match.h"

// The match's action list in flash (NVS). A save is atomic: after a power cut the stored list
// is either the previous or the new one.
namespace storage {

void begin();
void load(sb::Match& match);
void save(const sb::Match& match);

}  // namespace storage
