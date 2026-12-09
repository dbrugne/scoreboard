#pragma once

#include "canvas.h"

namespace sb {

// Hardware test screen. Each module shows a blue frame, a red mark in its top-left corner, a green
// arrow pointing up and its number, 1 to 4 from the left: a module mounted the other way round
// shows its mark in another corner, and a swapped colour channel shows a wrong colour.
// Below: the name of the latest pressed button (null = none), and one square per expander pin,
// P0 on the left, hollow when up and filled while down; no squares when the expander is absent.
void drawHardwareTest(Canvas& canvas, const char* buttonName, uint8_t heldMask, bool expanderDetected);

}  // namespace sb
