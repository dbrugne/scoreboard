#pragma once

#include "canvas.h"

namespace sb {

constexpr int kTextHeight = 7;

// 5×7 font, each font pixel drawn as a scale×scale square. Only the characters of the
// on-screen messages have a glyph (see kGlyphs in text.cpp); any other is drawn as a space.
void drawText(Canvas& canvas, int x, int y, const char* text, int scale, Color color);
int textWidth(const char* text, int scale);

}  // namespace sb
