#pragma once

#include <cstdint>

namespace sb {

constexpr int kDigitHeight = 52;
constexpr int kDigitWidth = 28;
constexpr int kNarrowOneWidth = 10;

// One row per entry, leftmost pixel in the highest of the glyph's `width` low bits.
extern const uint32_t kDigitRows[10][kDigitHeight];
// The tens digit: a "1" squeezed into kNarrowOneWidth columns.
extern const uint32_t kNarrowOneRows[kDigitHeight];

}  // namespace sb
