#include "animations.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

#include "layout.h"

namespace sb {

namespace {

constexpr float kPi = 3.14159265f;
constexpr uint32_t kFrameMs = 40;  // The step of the shakes and flickers, whatever the display's frame rate.

constexpr Color kWhite = rgb(255, 255, 255);
constexpr Color kYellow = rgb(255, 220, 0);
constexpr Color kOrange = rgb(255, 120, 0);
constexpr Color kRed = rgb(255, 30, 30);
constexpr Color kGrey = rgb(130, 130, 140);
constexpr Color kDark = rgb(70, 70, 70);
constexpr Color kBrown = rgb(160, 90, 30);
constexpr Color kCyan = rgb(0, 220, 255);
constexpr Color kPink = rgb(255, 75, 163);
constexpr Color kGreen = rgb(0, 220, 60);

// Every animation is drawn as if the left team had scored or fouled. For the right team the two
// score screens are mirrored first and each frame is mirrored back, which also turns the props
// (gun, glove) the right way round.
// before/after: the score screen on each side of the animation. For a point, win is the box of
// the scoring team's score and lose that of the other team's. For a foul, win is the box of the
// fouling team's score and circle the foul circle that fills.
struct Scene {
  Canvas before, after;
  Rect win, lose, circle;
  Rect zone;  // The scoring team's whole score zone.
  bool mirrored;
};

// The scene and the scratch canvas are static: 16 kB each, too much for the stack.
Scene scene;
Canvas scratch;

uint32_t hash(uint32_t v) {
  v ^= v >> 16;
  v *= 0x7FEB352Du;
  v ^= v >> 15;
  v *= 0x846CA68Bu;
  v ^= v >> 16;
  return v;
}
float rnd(uint32_t seed) { return (hash(seed) & 0xFFFFFF) / static_cast<float>(0x1000000); }
float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
float lerp(float a, float b, float u) { return a + (b - a) * u; }
float easeIn(float u) { return u * u; }
float easeOut(float u) { return 1 - (1 - u) * (1 - u); }
float easeOutBack(float u) {
  const float c = 1.70158f;
  return 1 + (c + 1) * powf(u - 1, 3) + c * (u - 1) * (u - 1);
}
// Progress of t through [from, to], 0 before and 1 after.
float phase(uint32_t t, uint32_t from, uint32_t to) {
  if (t <= from) return 0;
  if (t >= to) return 1;
  return static_cast<float>(t - from) / (to - from);
}
bool within(uint32_t t, uint32_t from, uint32_t to) { return t >= from && t < to; }

Color get(const Canvas& c, int x, int y) {
  return x >= 0 && x < kCanvasWidth && y >= 0 && y < kCanvasHeight ? c.pixels[y * kCanvasWidth + x] : 0;
}
Color dim(Color c, float f) {
  f = clamp01(f);
  const int r = static_cast<int>(((c >> 11) & 0x1F) * f), g = static_cast<int>(((c >> 5) & 0x3F) * f), b = static_cast<int>((c & 0x1F) * f);
  return static_cast<Color>((r << 11) | (g << 5) | b);
}
Color mix(Color a, Color b, float u) {
  u = clamp01(u);
  const int r = static_cast<int>(lerp((a >> 11) & 0x1F, (b >> 11) & 0x1F, u));
  const int g = static_cast<int>(lerp((a >> 5) & 0x3F, (b >> 5) & 0x3F, u));
  const int bl = static_cast<int>(lerp(a & 0x1F, b & 0x1F, u));
  return static_cast<Color>((r << 11) | (g << 5) | bl);
}

void mirror(Canvas& c) {
  for (int y = 0; y < kCanvasHeight; y++) {
    Color* row = c.pixels + y * kCanvasWidth;
    for (int x = 0; x < kCanvasWidth / 2; x++) std::swap(row[x], row[kCanvasWidth - 1 - x]);
  }
}

void clear(Canvas& out, Rect r) { out.fillRect(r.x, r.y, r.width, r.height, 0); }
Rect grow(Rect r, int n) { return {r.x - n, r.y - n, r.width + 2 * n, r.height + 2 * n}; }
Rect column(Rect r) { return {r.x, 0, r.width, kCanvasHeight}; }
float centreX(Rect r) { return r.x + r.width / 2.0f; }
float centreY(Rect r) { return r.y + r.height / 2.0f; }

// Copies the lit pixels of a region, moved by (dx, dy). tint, when set, replaces their colour.
void blit(Canvas& out, const Canvas& src, Rect r, int dx = 0, int dy = 0, Color tint = 0) {
  for (int y = r.y; y < r.y + r.height; y++) {
    for (int x = r.x; x < r.x + r.width; x++) {
      const Color c = get(src, x, y);
      if (c) out.set(x + dx, y + dy, tint ? tint : c);
    }
  }
}

// Copies a region scaled by (sx, sy). (ax, ay) is the point of the region that stays put: 0 = left
// or top edge, 1 = right or bottom edge.
void blitScaled(Canvas& out, const Canvas& src, Rect r, float sx, float sy, float ax, float ay, int dx = 0, int dy = 0, Color tint = 0) {
  const int w = static_cast<int>(lroundf(r.width * sx)), h = static_cast<int>(lroundf(r.height * sy));
  if (w <= 0 || h <= 0) return;
  const int ox = r.x + static_cast<int>(lroundf((r.width - w) * ax)) + dx;
  const int oy = r.y + static_cast<int>(lroundf((r.height - h) * ay)) + dy;
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      const int px = r.x + std::min(r.width - 1, static_cast<int>((i + 0.5f) * r.width / w));
      const int py = r.y + std::min(r.height - 1, static_cast<int>((j + 0.5f) * r.height / h));
      const Color c = get(src, px, py);
      if (c) out.set(ox + i, oy + j, tint ? tint : c);
    }
  }
}

void shift(Canvas& c, int dx, int dy) {
  if (!dx && !dy) return;
  Canvas& copy = scratch;
  copy = c;
  c.fill(0);
  for (int y = 0; y < kCanvasHeight; y++) {
    for (int x = 0; x < kCanvasWidth; x++) c.set(x + dx, y + dy, copy.pixels[y * kCanvasWidth + x]);
  }
}
// A shake that dies out between from and to.
void shake(Canvas& c, uint32_t t, uint32_t from, uint32_t to, int amplitude, bool vertical) {
  if (!within(t, from, to)) return;
  const int a = static_cast<int>(lroundf(amplitude * (1 - phase(t, from, to)))) * (((t - from) / kFrameMs) % 2 ? 1 : -1);
  shift(c, vertical ? 0 : a, vertical ? a : 0);
}

void disc(Canvas& out, float cx, float cy, float radius, Color color) {
  for (int y = static_cast<int>(cy - radius - 1); y <= cy + radius + 1; y++) {
    for (int x = static_cast<int>(cx - radius - 1); x <= cx + radius + 1; x++) {
      if (hypotf(x + 0.5f - cx, y + 0.5f - cy) <= radius) out.set(x, y, color);
    }
  }
}
void ring(Canvas& out, float cx, float cy, float radius, float thickness, Color color, bool onlyDark) {
  for (int y = static_cast<int>(cy - radius - 2); y <= cy + radius + 2; y++) {
    for (int x = static_cast<int>(cx - radius - 2); x <= cx + radius + 2; x++) {
      if (fabsf(hypotf(x + 0.5f - cx, y + 0.5f - cy) - radius) > thickness / 2) continue;
      if (onlyDark && get(out, x, y)) continue;
      out.set(x, y, color);
    }
  }
}
void line(Canvas& out, int x0, int y0, int x1, int y1, Color color) {
  const int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  for (int err = dx + dy;;) {
    out.set(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    const int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}
// Pixel art: one character per pixel, '.' transparent.
template <typename Palette>
void sprite(Canvas& out, int x, int y, std::initializer_list<const char*> rows, Palette palette, int rowHeight = 1) {
  int j = 0;
  for (const char* row : rows) {
    for (int i = 0; row[i]; i++) {
      if (row[i] != '.') out.fillRect(x + i, y + j * rowHeight, 1, rowHeight, palette(row[i]));
    }
    j++;
  }
}

// Every lit pixel of a region flies off on its own path. tau: seconds since the burst.
template <typename Tint>
void burst(Canvas& out, const Canvas& src, Rect r, float tau, float speed, float gravity, uint32_t seed, Tint color, float biasX = 0,
           float biasY = 0, int step = 1) {
  uint32_t i = 0;
  for (int y = r.y; y < r.y + r.height; y++) {
    for (int x = r.x; x < r.x + r.width; x++) {
      const Color c = get(src, x, y);
      if (!c || (i++ % step)) continue;
      const float angle = rnd(seed + i * 3) * 2 * kPi, v = speed * (0.3f + 0.7f * rnd(seed + i * 3 + 1));
      out.set(static_cast<int>(x + (cosf(angle) * v + biasX) * tau),
              static_cast<int>(y + (sinf(angle) * v + biasY) * tau + gravity * tau * tau / 2), color(i, c));
    }
  }
}
// Particles thrown from one point.
template <typename Tint>
void spray(Canvas& out, float cx, float cy, int count, float tau, float speed, float gravity, uint32_t seed, Tint color) {
  for (int i = 0; i < count; i++) {
    const float angle = rnd(seed + i * 5) * 2 * kPi, v = speed * (0.35f + 0.65f * rnd(seed + i * 5 + 1));
    out.set(static_cast<int>(cx + cosf(angle) * v * tau), static_cast<int>(cy + sinf(angle) * v * tau + gravity * tau * tau / 2), color(i));
  }
}
// One-pixel sparkles on the dark pixels of the whole screen.
void sparkles(Canvas& out, uint32_t t, int count, uint32_t seed) {
  for (int i = 0; i < count; i++) {
    const uint32_t h = hash(seed + i * 31 + (t / 80) * 977);
    const int x = h % kCanvasWidth, y = (h >> 8) % kCanvasHeight;
    if (!get(out, x, y)) out.set(x, y, (h >> 16) & 1 ? kYellow : kWhite);
  }
}

using Draw = void (*)(Canvas&, const Scene&, uint32_t);

// ---------------------------------------------------------------- points

void pointExplosion(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t boom = 500;
  out = s.after;
  clear(out, s.win);
  // The old digit shakes harder and harder and heats up.
  if (t < boom) {
    const float u = phase(t, 0, boom);
    const int a = static_cast<int>(lroundf(1 + 3 * u));
    const uint32_t frame = t / kFrameMs;
    blit(out, s.before, s.win, static_cast<int>(hash(frame * 2) % (2 * a + 1)) - a, static_cast<int>(hash(frame * 2 + 1) % (2 * a + 1)) - a,
         mix(kWhite, kYellow, u));
    return;
  }
  if (t < boom + 80) {
    blit(out, s.before, s.win, 0, 0, kWhite);
    return;
  }
  const float tau = (t - boom - 80) / 1000.0f;
  if (t >= boom + 530) {
    const float scale = easeOutBack(phase(t, boom + 530, boom + 980));
    blitScaled(out, s.after, s.win, scale, scale, 0.5f, 0.5f);
  }
  if (t < boom + 980) burst(out, s.before, s.win, tau, 80, 170, 1, [&](uint32_t, Color) { return tau < 0.2f ? kWhite : tau < 0.5f ? kYellow : dim(kOrange, 1.6f - tau); });
  if (within(t, boom + 80, boom + 1030)) sparkles(out, t, 22, 7);
}

void pointShotgun(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t fire = 700;
  out = t >= fire ? s.after : s.before;
  if (within(t, fire, fire + 100)) blit(out, s.after, s.win, 0, 0, kYellow);
  // The other team's digit: blown away, then put back together.
  if (t >= fire + 40) {
    clear(out, s.lose);
    if (t < 1250) {
      const float tau = (t - fire - 40) / 1000.0f;
      burst(out, s.before, s.lose, tau, 55, 130, 3, [&](uint32_t, Color) { return tau < 0.15f ? kWhite : dim(kWhite, 1.3f - tau * 1.6f); }, 95);
    } else {
      const float u = phase(t, 1250, 1700);
      for (int y = s.lose.y; y < s.lose.y + s.lose.height; y++) {
        for (int x = s.lose.x; x < s.lose.x + s.lose.width; x++) {
          if (get(s.after, x, y) && rnd(x * 131 + y * 7) < u) out.set(x, y, get(s.after, x, y));
        }
      }
    }
  }
  // The gun comes in from the left edge in front of everything, pumps, fires, recoils and leaves.
  if (t < 1600) {
    const int hidden = -32, shown = s.lose.x - 36;
    float x = lerp(hidden, shown, easeOut(phase(t, 0, 400)));
    if (within(t, 450, 530)) x -= 3;
    if (within(t, fire, fire + 200)) x -= 4 * (1 - phase(t, fire, fire + 200));
    if (t >= 1200) x = lerp(shown, hidden, easeIn(phase(t, 1200, 1600)));
    const int gx = static_cast<int>(lroundf(x)), gy = 22;
    sprite(out, gx, gy,
           {"........GGGGGGGGGGGGGGGGGGGGGGGG", "BBBB....GGGGGGGGGGGGGGGGGGGGGGGG", "BBBBBBBBDDDDDDDDDDDDDDDDDDDDDDDD", "BBBBBBBBBDDDDPPPPPPPPPDDDDDDDDD.",
            "BBBBBBBBB....PPPPPPPPP..........", "BBBBBBB..DD.....................", "BBBBBB...D......................", "BBBBB...........................",
            "BBBB............................"},
           [](char c) { return c == 'G' ? kGrey : c == 'D' ? kDark : c == 'P' ? kOrange : kBrown; }, 2);
    if (within(t, fire, fire + 120)) {
      disc(out, gx + 37, gy + 3, 7, kYellow);
      disc(out, gx + 36, gy + 3, 3.5f, kWhite);
      for (int i = 0; i < 11; i++) out.set(gx + 38 + static_cast<int>(phase(t, fire, fire + 120) * 26) + (i * 5) % 9, gy - 2 + i, kYellow);
    }
  }
}

void pointPunch(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t hit = 320;
  out = t >= hit ? s.after : s.before;
  if (within(t, hit, hit + 100)) blit(out, s.after, s.win, 0, 0, kYellow);
  // The other team's digit is knocked to the right and wobbles back.
  if (t >= hit) {
    clear(out, s.lose);
    const float away = easeOut(phase(t, hit, hit + 250)), back = phase(t, 850, 1350);
    const float dx = t < 850 ? 26 * away : 26 * (1 - easeOut(back)) * cosf(back * 4 * kPi);
    blit(out, s.before, s.lose, static_cast<int>(lroundf(dx)), static_cast<int>(lroundf(-6 * sinf(kPi * phase(t, hit, hit + 250)))));
  }
  // The glove on its spring, from the left edge, in front of everything.
  if (t < 800) {
    const int x0 = 0, reach = s.lose.x - 12;
    const float u = t < hit ? easeIn(phase(t, 0, hit)) : 1 - easeOut(phase(t, hit + 150, 800));
    const int gx = static_cast<int>(lroundf(lerp(x0 - 13, reach, u))), gy = 26;
    for (int x = x0; x < gx; x++) out.fillRect(x, gy + 5 + ((x - x0) / 2 % 2 ? 3 : -2), 1, 2, kGrey);
    sprite(out, gx, gy,
           {"...RRRRRRR...", "..RRRRRRRRR..", "WWRRRRRRRRRR.", "WWRRRRRRRRRRR", "WWRRRRRRRRRRR", "WWRRRRRRRRRRR", "WWRRRRRRRRRRR", "WWRRRRRRRRRRR",
            "WWRRRRRRRRRRR", "WWRRRRRRRRRRR", "WWRRRRRRRRRR.", "..RRRRRRRRR..", "...RRRRRRR..."},
           [](char c) { return c == 'W' ? kWhite : kRed; });
  }
  if (within(t, hit, hit + 280)) {
    const float tau = (t - hit) / 1000.0f;
    spray(out, s.lose.x + 2, 32, 9, tau, 70, 60, 11, [](uint32_t i) { return i % 2 ? kYellow : kWhite; });
  }
}

void pointCrush(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t land = 420;
  const int blockW = std::max(36, s.lose.width + 8), blockH = 26, top = s.lose.y, floor = s.lose.y + s.lose.height, flat = 6;
  out = t >= land ? s.after : s.before;
  if (within(t, land, land + 100)) blit(out, s.after, s.win, 0, 0, kYellow);
  // Bottom edge of the block: falls, squashes the digit, rests, lifts.
  float bottom = -2;
  if (t < 300) bottom = lerp(-2, top, easeIn(phase(t, 0, 300)));
  else if (t < land) bottom = lerp(top, floor - flat, phase(t, 300, land));
  else if (t < 900) bottom = floor - flat;
  else bottom = lerp(floor - flat, -2, easeIn(phase(t, 900, 1150)));
  float height = 1;  // Of the squashed digit, as a share of its own.
  if (t >= 300 && t < 1150) height = std::min(1.0f, (floor - std::max(bottom, static_cast<float>(top))) / s.lose.height);
  if (t >= land && t < 1150) height = static_cast<float>(flat) / s.lose.height;
  if (t >= 1150) {
    const float u = phase(t, 1150, 1700);
    height = 1 + (static_cast<float>(flat) / s.lose.height - 1) * expf(-5 * u) * cosf(u * 9);
  }
  clear(out, grow(s.lose, 4));
  blitScaled(out, s.before, s.lose, 1 + (1 - std::min(height, 1.0f)) * 0.25f, height, 0.5f, 1.0f);
  if (t < 1150) {
    const int bx = static_cast<int>(centreX(s.lose)) - blockW / 2, by = static_cast<int>(lroundf(bottom)) - blockH;
    out.fillRect(bx, by, blockW, blockH, kGrey);
    out.fillRect(bx, by, blockW, 2, rgb(190, 190, 200));
    out.fillRect(bx, by + blockH - 2, blockW, 2, kDark);
    out.fillRect(bx, by, 2, blockH, kDark);
    out.fillRect(bx + blockW - 2, by, 2, blockH, kDark);
  }
  if (within(t, land, land + 350)) {
    const float tau = (t - land) / 1000.0f;
    spray(out, centreX(s.lose) - 18, floor - 1, 8, tau, 50, 90, 21, [&](uint32_t) { return dim(kGrey, 1.2f - tau * 3); });
    spray(out, centreX(s.lose) + 18, floor - 1, 8, tau, 50, 90, 22, [&](uint32_t) { return dim(kGrey, 1.2f - tau * 3); });
  }
  shake(out, t, land, land + 220, 3, true);
}

void pointSlot(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  clear(out, column(s.zone));
  // The reel: the old score, five passing digits, the new score.
  const int passing[] = {8, 1, 6, 9, 2}, count = 7, pitch = 60;
  const float u = phase(t, 0, 1150), pos = (count - 1) * pitch * (1 - powf(1 - u, 3));
  const Color tint = u < 0.55f ? kGrey : kWhite;
  for (int k = 0; k < count; k++) {
    const int dy = static_cast<int>(lroundf(pos)) - k * pitch;
    if (dy <= -(s.zone.y + s.zone.height) || dy >= kCanvasHeight - s.zone.y) continue;
    if (k == 0) {
      blit(out, s.before, s.zone, 0, dy, tint);
    } else if (k == count - 1) {
      blit(out, s.after, s.zone, 0, dy, tint);
    } else {
      // Drawn on the team's own side, then brought to the left like the rest of the scene.
      const Team team = s.mirrored ? Team::Right : Team::Left;
      Score passingScore;
      passingScore.of(team).points = static_cast<uint8_t>(passing[k - 1]);
      drawScore(scratch, passingScore);
      if (s.mirrored) mirror(scratch);
      blit(out, scratch, s.zone, 0, dy, tint);
    }
  }
  if (u < 1) {
    for (int i = 0; i < 4; i++) {
      out.fillRect(s.zone.x, 31 - i, 4 - i, 1, kYellow);
      out.fillRect(s.zone.x, 32 + i, 4 - i, 1, kYellow);
      out.fillRect(s.zone.x + s.zone.width - 4 + i, 31 - i, 4 - i, 1, kYellow);
      out.fillRect(s.zone.x + s.zone.width - 4 + i, 32 + i, 4 - i, 1, kYellow);
    }
  }
}

void pointDrop(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  clear(out, column(s.win));
  const uint32_t land = 400;
  const float u = phase(t, land, 1000);
  const int y = t < land ? static_cast<int>(lroundf(lerp(-60, 0, easeIn(phase(t, 0, land))))) : static_cast<int>(lroundf(-12 * fabsf(sinf(kPi * u * 2.5f)) * (1 - u)));
  if (t < land) blit(out, s.before, s.win, 0, y + 60);
  blit(out, s.after, s.win, 0, y);
  if (within(t, land, land + 250)) {
    const float tau = (t - land) / 1000.0f;
    spray(out, centreX(s.win), s.win.y + s.win.height, 14, tau, 60, 150, 31, [&](uint32_t) { return dim(kWhite, 1 - tau * 4); });
  }
  shake(out, t, land, land + 160, 2, true);
}

void pointRocket(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  clear(out, column(s.win));
  const uint32_t launch = 350;
  if (t < 950) {
    const int dy = -static_cast<int>(lroundf(75 * easeIn(phase(t, launch, 900))));
    const int dx = t < launch ? ((t / kFrameMs) % 2 ? 1 : -1) : 0;
    blit(out, s.before, s.win, dx, dy);
    const int base = s.win.y + s.win.height + dy, length = t < launch ? 1 + static_cast<int>(5 * phase(t, 0, launch)) : 12;
    for (int y = base; y < base + length; y++) {
      for (int x = s.win.x + 4; x < s.win.x + s.win.width - 4; x++) {
        const float r = rnd(x * 17 + y * 3 + t);
        if (r < 0.75f - 0.05f * (y - base)) out.set(x, y, r < 0.2f ? kWhite : r < 0.45f ? kYellow : kOrange);
      }
    }
    for (int i = 0; i < 30 && t >= launch; i++) {
      const uint32_t h = hash(i * 91);
      const int y = base + 12 + static_cast<int>((h >> 4) % 50);
      if (y < kCanvasHeight) out.set(s.win.x + static_cast<int>(h % s.win.width), y, dim(kGrey, 0.9f - phase(t, launch, 950) * 0.7f));
    }
  }
  if (t >= 850) blit(out, s.after, s.win, 0, static_cast<int>(lroundf(64 * (1 - easeOut(phase(t, 850, 1450))))));
}

void pointMelt(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  clear(out, column(s.win));
  for (int x = s.win.x; x < s.win.x + s.win.width; x++) {
    const Rect strip{x, s.win.y, 1, s.win.height};
    const uint32_t out0 = static_cast<uint32_t>(rnd(x * 7) * 400);
    if (t < out0 + 450) blit(out, s.before, strip, 0, static_cast<int>(lroundf(80 * easeIn(phase(t, out0, out0 + 450)))));
    const uint32_t in0 = 600 + static_cast<uint32_t>(rnd(x * 7 + 99) * 350);
    if (t >= in0) blit(out, s.after, strip, 0, -static_cast<int>(lroundf(64 * (1 - easeOut(phase(t, in0, in0 + 400))))));
  }
}

void pointGlitch(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  if (t >= 750) {
    if (t < 830) blit(out, s.after, s.win, 0, 0, kCyan);
    return;
  }
  clear(out, grow(s.win, 3));
  const float u = phase(t, 0, 750), amplitude = 12 * sinf(kPi * u);
  const uint32_t frame = t / 60;
  for (int band = 0; band < s.win.height; band += 4) {
    const Rect rows{s.win.x, s.win.y + band, s.win.width, 4};
    const int dx = static_cast<int>(lroundf((rnd(frame * 53 + band) - 0.5f) * 2 * amplitude));
    const Canvas& src = rnd(frame * 53 + band + 1) < u ? s.after : s.before;
    blit(out, src, rows, dx - 2, 0, kCyan);
    blit(out, src, rows, dx + 2, 0, kPink);
    blit(out, src, rows, dx, 0, kWhite);
  }
  for (int i = 0; i < 4; i++) {
    const uint32_t h = hash(frame * 17 + i);
    out.fillRect(s.win.x - 3 + static_cast<int>(h % s.win.width), s.win.y + static_cast<int>((h >> 8) % s.win.height), 5 + static_cast<int>((h >> 16) % 10), 2, i % 2 ? kCyan : kPink);
  }
}

void pointLaser(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t fire = 250;
  out = t >= fire ? s.after : s.before;
  if (within(t, fire, fire + 100)) blit(out, s.after, s.win, 0, 0, kRed);
  const int split = s.lose.height / 2, cut = s.lose.y + split;
  const float d = 6 * easeOut(phase(t, 350, 600)) - 6 * easeIn(phase(t, 1050, 1400));
  const int dx = static_cast<int>(lroundf(d)), dy = static_cast<int>(lroundf(d / 3));
  clear(out, grow(s.lose, 2));
  blit(out, s.before, {s.lose.x, s.lose.y, s.lose.width, split}, dx, -dy);
  blit(out, s.before, {s.lose.x, cut, s.lose.width, s.lose.height - split}, -dx, dy);
  if (within(t, 350, 1100)) {
    const Color glow = dim(kOrange, 1.3f - phase(t, 350, 1100));
    blit(out, s.before, {s.lose.x, cut - 2, s.lose.width, 2}, dx, -dy, glow);
    blit(out, s.before, {s.lose.x, cut, s.lose.width, 2}, -dx, dy, glow);
  }
  if (t < 700 && (t / kFrameMs) % 4 != 3) {
    const int x0 = s.win.x + s.win.width + 1, x1 = static_cast<int>(lerp(x0, kCanvasWidth, phase(t, 0, fire)));
    out.fillRect(x0, cut - 1, x1 - x0, 3, kRed);
    out.fillRect(x0, cut, x1 - x0, 1, kWhite);
  }
  if (within(t, fire, 700)) {
    const float tau = ((t - fire) % 200) / 1000.0f;
    spray(out, centreX(s.lose), cut, 10, tau, 90, 200, t / 200, [](uint32_t i) { return i % 2 ? kYellow : kWhite; });
  }
}

void pointFireworks(Canvas& out, const Scene& s, uint32_t t) {
  struct Rocket { uint32_t launch; int x, y; Color color; };
  const Rocket rockets[] = {{0, 64, 14, kYellow}, {250, 100, 22, kPink}, {500, 20, 12, kCyan}, {800, 78, 10, kGreen}, {950, 44, 26, kWhite}};
  const uint32_t first = 300;
  out = t >= first ? s.after : s.before;
  int index = 0;
  for (const Rocket& r : rockets) {
    index++;
    const uint32_t boom = r.launch + 300;
    if (within(t, r.launch, boom)) {
      const int y = static_cast<int>(lerp(63, r.y, easeOut(phase(t, r.launch, boom))));
      out.set(r.x, y, kWhite);
      out.set(r.x, y + 1, kOrange);
      out.set(r.x, y + 2, dim(kOrange, 0.5f));
    }
    if (within(t, boom, boom + 750)) {
      const float tau = (t - boom) / 1000.0f;
      spray(out, r.x, r.y, 60, tau, 55, 45, index * 100, [&](uint32_t i) { return (i + t / 80) % 5 == 0 ? kWhite : dim(r.color, 1.4f - tau * 1.4f); });
    }
    if (within(t, boom, boom + 90)) blit(out, s.after, s.win, 0, 0, r.color);
  }
}

void pointFlip(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  clear(out, s.win);
  const float u = phase(t, 0, 700), width = fabsf(cosf(u * kPi));
  blitScaled(out, u < 0.5f ? s.before : s.after, s.win, width, 1, 0.5f, 0.5f, 0, 0, width < 0.999f ? dim(kWhite, 0.45f + 0.55f * width) : 0);
}

void pointPop(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t pop = 650;
  out = s.after;
  clear(out, grow(s.win, 3));
  if (t < pop) {
    const float scale = 1 + 0.45f * easeIn(phase(t, 0, pop)) + 0.03f * sinf(t / 25.0f);
    blitScaled(out, s.before, s.win, scale, scale, 0.5f, 0.5f, 0, 0, mix(kWhite, kPink, phase(t, 0, pop)));
    return;
  }
  const float tau = (t - pop) / 1000.0f;
  const Color confetti[] = {kPink, kYellow, kCyan, kGreen, kWhite, kOrange};
  if (t >= 800) {
    const float scale = lerp(0.2f, 1, easeOutBack(phase(t, 800, 1250)));
    blitScaled(out, s.after, s.win, scale, scale, 0.5f, 0.5f);
  }
  burst(out, s.before, s.win, tau, 120, 210, 5, [&](uint32_t i, Color) { return confetti[i % 6]; }, 0, -40, 3);
  if (t < pop + 120) ring(out, centreX(s.win), centreY(s.win), 20 + 120 * tau, 2, kWhite, true);
}

void pointLightning(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t strike = 150;
  out = t >= strike ? s.after : s.before;
  if (within(t, strike, strike + 100)) blit(out, s.after, s.win, 0, 0, kYellow);
  const bool flash = within(t, 150, 240) || within(t, 300, 370) || within(t, 430, 510);
  if (t >= strike) {
    clear(out, grow(s.lose, 2));
    if (flash) {
      blit(out, s.before, s.lose, (t / kFrameMs) % 2 ? 1 : -1, 0, kYellow);
    } else if (t < 1100) {
      for (int y = s.lose.y; y < s.lose.y + s.lose.height; y++) {
        for (int x = s.lose.x; x < s.lose.x + s.lose.width; x++) {
          if (get(s.before, x, y)) out.set(x, y, rnd(x * 13 + y * 29 + (t / 120) * 7) < 0.06f ? kOrange : kDark);
        }
      }
      for (int i = 0; i < 12; i++) {
        const uint32_t h = hash(i * 77);
        const float rise = fmodf((t + (h % 600)) / 600.0f, 1);
        out.set(s.lose.x + static_cast<int>(h % s.lose.width) + static_cast<int>(3 * sinf(rise * 6 + i)), s.lose.y + 8 - static_cast<int>(rise * 14), dim(kGrey, 1 - rise));
      }
    } else {
      blit(out, s.before, s.lose, 0, 0, mix(kDark, kWhite, phase(t, 1100, 1400)));
    }
  }
  if (flash) {
    int x = static_cast<int>(centreX(s.lose)) + 8, y = 0;
    for (int segment = 0; segment < 4; segment++) {
      const int nx = static_cast<int>(centreX(s.lose)) + static_cast<int>((rnd(t / 70 * 9 + segment) - 0.5f) * 22), ny = y + 5;
      line(out, x - 1, y, nx - 1, ny, kYellow);
      line(out, x + 1, y, nx + 1, ny, kYellow);
      line(out, x, y, nx, ny, kWhite);
      x = nx;
      y = ny;
    }
  }
}

// ---------------------------------------------------------------- fouls

void foulPulse(Canvas& out, const Scene& s, uint32_t t) {
  out = s.after;
  if (t < 100) blit(out, s.after, s.circle, 0, 0, kWhite);
  for (uint32_t k = 0; k < 3; k++) {
    const float u = phase(t, k * 150, k * 150 + 500);
    if (u > 0 && u < 1) ring(out, centreX(s.circle), centreY(s.circle), 7 + u * 34, 1.6f, dim(kFoulColor, 1 - u), true);
  }
}

void foulCard(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t done = 1150;
  out = t >= done ? s.after : s.before;
  if (t >= done) {
    if (t < done + 100) blit(out, s.after, s.circle, 0, 0, kWhite);
    return;
  }
  const float fly = easeIn(phase(t, 750, done));
  const float scale = t < 200 ? easeOutBack(phase(t, 0, 200)) : lerp(1, 0.3f, fly);
  const float cx = lerp(centreX(s.win), centreX(s.circle), fly) + (within(t, 200, 750) ? 1.5f * sinf(t / 60.0f) : 0);
  const float cy = lerp(32, centreY(s.circle), fly);
  const int w = static_cast<int>(lroundf(22 * scale)), h = static_cast<int>(lroundf(32 * scale));
  const int x = static_cast<int>(lroundf(cx - w / 2.0f)), y = static_cast<int>(lroundf(cy - h / 2.0f));
  if (w < 2 || h < 2) return;
  out.fillRect(x - 1, y - 1, w + 2, h + 2, 0);
  out.fillRect(x + 1, y, w - 2, h, kYellow);
  out.fillRect(x, y + 1, w, h - 2, kYellow);
  if (w > 10) out.fillRect(x + 3, y + 3, 2, h / 3, kWhite);
}

void foulStamp(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t land = 280;
  out = t >= land ? s.after : s.before;
  if (t < land) {
    blit(out, s.after, s.circle, 0, -static_cast<int>(lroundf((s.circle.y + s.circle.height) * (1 - easeIn(phase(t, 0, land))))));
    return;
  }
  if (t < land + 80) blit(out, s.after, s.circle, 0, 0, kWhite);
  const float u = phase(t, land, land + 350);
  if (u < 1) ring(out, centreX(s.circle), centreY(s.circle), 8 + u * 20, 1.6f, dim(kWhite, 1 - u), true);
  shake(out, t, land, land + 240, 3, true);
}

void foulLiquid(Canvas& out, const Scene& s, uint32_t t) {
  out = s.before;
  if (t >= 900) {
    out = s.after;
    return;
  }
  const float level = s.circle.y + s.circle.height - s.circle.height * phase(t, 100, 900);
  const int cx = static_cast<int>(centreX(s.circle));
  if (t < 850) out.fillRect(cx - 1, 0, 2, std::min(static_cast<int>(level), static_cast<int>(t / 3)), kFoulColor);
  for (int y = s.circle.y; y < s.circle.y + s.circle.height; y++) {
    for (int x = s.circle.x; x < s.circle.x + s.circle.width; x++) {
      if (get(s.after, x, y) && y >= level + 1.3f * sinf(x * 0.9f + t / 70.0f)) out.set(x, y, kFoulColor);
    }
  }
  blit(out, s.before, s.circle);
}

void foulCoin(Canvas& out, const Scene& s, uint32_t t) {
  out = s.before;
  clear(out, {s.circle.x, s.circle.y - 4, s.circle.width, s.circle.height + 4});
  const float u = phase(t, 0, 1050), angle = 5 * kPi * easeOut(u);
  const bool filled = static_cast<int>(angle / kPi + 0.5f) % 2 == 1;
  blitScaled(out, filled ? s.after : s.before, s.circle, std::max(0.08f, fabsf(cosf(angle))), 1, 0.5f, 0.5f, 0, -static_cast<int>(lroundf(4 * sinf(kPi * u))));
}

void foulSplat(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t hit = 450;
  out = t >= hit ? s.after : s.before;
  const float cx = centreX(s.circle), cy = centreY(s.circle);
  if (t < hit) {
    const float u = phase(t, 0, hit), x = lerp(124, cx, u), y = lerp(54, cy, u) - 30 * sinf(kPi * u);
    disc(out, x, y, 3.2f, kRed);
    out.set(static_cast<int>(x), static_cast<int>(y - 4), kGreen);
    out.set(static_cast<int>(x) - 1, static_cast<int>(y - 3), kGreen);
    return;
  }
  const float tau = (t - hit) / 1000.0f;
  blit(out, s.after, s.circle, 0, 0, mix(kRed, kFoulColor, phase(t, hit + 150, hit + 600)));
  if (t < hit + 550) spray(out, cx, cy, 30, tau, 75, 150, 41, [&](uint32_t i) { return dim(i % 3 ? kRed : kOrange, 1.3f - tau * 2); });
  shake(out, t, hit, hit + 160, 2, false);
}

void foulAngry(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t calm = 700;
  out = s.before;
  if (t >= 600 || (t / 100) % 2) blit(out, s.after, s.circle);
  clear(out, grow(s.win, 2));
  if (t >= calm) {
    blit(out, s.before, s.win, 0, 0, mix(kRed, kWhite, phase(t, calm, 1000)));
    return;
  }
  blit(out, s.before, s.win, (t / kFrameMs) % 2 ? 2 : -2, 0, kRed);
  for (int i = 0; i < 10; i++) {
    const uint32_t h = hash(i * 13 + t / 60);
    out.set(s.win.x + static_cast<int>(h % s.win.width), static_cast<int>((h >> 8) % 5), i % 2 ? kWhite : kGrey);
  }
}

void foulMallet(Canvas& out, const Scene& s, uint32_t t) {
  const uint32_t hit = 400;
  out = t >= hit ? s.after : s.before;
  const int raised = s.circle.y - 8, wound = s.circle.y - 13, down = s.circle.y + 2;
  float bottom;
  if (t < 200) bottom = lerp(-2, raised, easeOut(phase(t, 0, 200)));
  else if (t < 320) bottom = lerp(raised, wound, easeOut(phase(t, 200, 320)));
  else if (t < hit) bottom = lerp(wound, down, easeIn(phase(t, 320, hit)));
  else if (t < 650) bottom = down;
  else bottom = lerp(down, -2, easeIn(phase(t, 650, 1000)));
  if (within(t, hit, hit + 80)) blit(out, s.after, s.circle, 0, 0, kWhite);
  if (within(t, hit, hit + 300)) {
    const float tau = (t - hit) / 1000.0f;
    spray(out, centreX(s.circle), s.circle.y + 3, 12, tau, 70, 120, 51, [](uint32_t i) { return i % 2 ? kYellow : kWhite; });
  }
  if (t < 1000) {
    const int y = static_cast<int>(lroundf(bottom)), x = s.circle.x - 1;
    out.fillRect(x + 7, y - 30, 3, 22, kBrown);
    out.fillRect(x, y - 8, 16, 8, kGrey);
    out.fillRect(x, y - 8, 16, 2, rgb(200, 200, 210));
    out.fillRect(x, y - 2, 16, 2, kDark);
  }
  shake(out, t, hit, hit + 200, 2, true);
}

struct Entry {
  AnimationInfo info;
  Draw draw;
};

const Entry kPointAnimations[] = {
    {{"P01", "Explosion", 1650}, pointExplosion},
    {{"P02", "Shotgun", 1800}, pointShotgun},
    {{"P03", "Punch", 1450}, pointPunch},
    {{"P04", "Crushing block", 1700}, pointCrush},
    {{"P05", "Slot machine", 1250}, pointSlot},
    {{"P06", "Drop and bounce", 1000}, pointDrop},
    {{"P07", "Rocket", 1500}, pointRocket},
    {{"P08", "Melt", 1400}, pointMelt},
    {{"P09", "Glitch", 900}, pointGlitch},
    {{"P10", "Laser cut", 1500}, pointLaser},
    {{"P11", "Fireworks", 2050}, pointFireworks},
    {{"P12", "Flip", 700}, pointFlip},
    {{"P13", "Inflate and pop", 1500}, pointPop},
    {{"P14", "Lightning", 1400}, pointLightning},
};

const Entry kFoulAnimations[] = {
    {{"F01", "Pulse rings", 900}, foulPulse},
    {{"F02", "Yellow card", 1300}, foulCard},
    {{"F03", "Stamp", 800}, foulStamp},
    {{"F04", "Liquid fill", 950}, foulLiquid},
    {{"F05", "Coin flip", 1100}, foulCoin},
    {{"F06", "Tomato", 1100}, foulSplat},
    {{"F07", "Angry digit", 1000}, foulAngry},
    {{"F08", "Mallet", 1050}, foulMallet},
};

const Entry* playing = &kPointAnimations[0];

// The box around the lit pixels of both screens inside a zone.
Rect litBounds(const Canvas& a, const Canvas& b, Rect zone) {
  int x0 = kCanvasWidth, y0 = kCanvasHeight, x1 = -1, y1 = -1;
  for (int y = zone.y; y < zone.y + zone.height; y++) {
    for (int x = zone.x; x < zone.x + zone.width; x++) {
      if (!get(a, x, y) && !get(b, x, y)) continue;
      x0 = std::min(x0, x); x1 = std::max(x1, x);
      y0 = std::min(y0, y); y1 = std::max(y1, y);
    }
  }
  return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

}  // namespace

bool animationFor(Action action, const Score& before, const Score& after, AnimationKind& kind, Team& team) {
  const Team acting = teamOf(action);
  if (!isFoul(action)) {
    kind = AnimationKind::Point;
    team = acting;
    return after.of(acting).points > before.of(acting).points;
  }
  if (after.of(acting).fouls > before.of(acting).fouls) {
    kind = AnimationKind::Foul;
    team = acting;
    return true;
  }
  // The third foul: the penalty point, when the other team can still take one.
  kind = AnimationKind::Point;
  team = opponent(acting);
  return after.of(team).points > before.of(team).points;
}

size_t animationCount(AnimationKind kind) {
  return kind == AnimationKind::Point ? sizeof(kPointAnimations) / sizeof(Entry) : sizeof(kFoulAnimations) / sizeof(Entry);
}

const AnimationInfo& animationInfo(AnimationKind kind, size_t index) {
  return (kind == AnimationKind::Point ? kPointAnimations : kFoulAnimations)[index].info;
}

void startAnimation(AnimationKind kind, size_t index, Team team, const Score& before, const Score& after) {
  playing = &(kind == AnimationKind::Point ? kPointAnimations : kFoulAnimations)[index];
  scene.mirrored = team == Team::Right;
  drawScore(scene.before, before);
  drawScore(scene.after, after);
  if (scene.mirrored) {
    mirror(scene.before);
    mirror(scene.after);
  }
  // The layout is symmetric: once mirrored, the right team's zones are the left team's.
  scene.zone = scoreZone(Team::Left);
  scene.win = litBounds(scene.before, scene.after, scene.zone);
  scene.lose = litBounds(scene.before, scene.after, scoreZone(Team::Right));
  scene.circle = foulCircle(Team::Left, std::min<int>(before.of(team).fouls, kFoulsPerPenalty - 1));
}

void drawAnimation(Canvas& canvas, uint32_t elapsedMs) {
  if (elapsedMs >= playing->info.durationMs) canvas = scene.after;
  else playing->draw(canvas, scene, elapsedMs);
  if (scene.mirrored) mirror(canvas);
}

}  // namespace sb
