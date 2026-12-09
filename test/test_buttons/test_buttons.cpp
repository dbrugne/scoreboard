#include <unity.h>

#include <vector>

#include "buttons.h"

using namespace sb;

namespace {

constexpr uint8_t bit(Button button) { return 1 << static_cast<int>(button); }
constexpr uint8_t kPointLeft = bit(Button::PointLeft);
constexpr uint8_t kFoulLeft = bit(Button::FoulLeft);
constexpr uint8_t kUndo = bit(Button::Undo);
constexpr uint8_t kFoulRight = bit(Button::FoulRight);
constexpr uint8_t kPointRight = bit(Button::PointRight);
constexpr uint8_t kBrightness = bit(Button::Brightness);
constexpr uint8_t kReset = bit(Button::Reset);

// Drives Buttons with a 10 ms polling clock and collects the events.
struct Bench {
  Buttons buttons;
  uint32_t now = 0;
  std::vector<InputEvent> events;

  void hold(uint8_t mask, uint32_t durationMs) {
    for (uint32_t end = now + durationMs; now < end; now += 10) {
      InputEvent out[kButtonCount];
      const size_t n = buttons.poll(mask, now, out);
      events.insert(events.end(), out, out + n);
    }
  }
  void press(uint8_t mask) {
    hold(mask, 100);
    hold(0, 100);
  }
};

void expectEvent(const Bench& b, size_t index, Command command, bool ignored) {
  TEST_ASSERT_GREATER_THAN(index, b.events.size());
  TEST_ASSERT_EQUAL(static_cast<int>(command), static_cast<int>(b.events[index].command));
  TEST_ASSERT_EQUAL(ignored, b.events[index].ignored);
}

}  // namespace

void setUp() {}
void tearDown() {}

static void test_point_fires_on_press_once() {
  Bench b;
  b.hold(kPointLeft, 500);
  TEST_ASSERT_EQUAL(1, b.events.size());
  expectEvent(b, 0, Command::PointLeft, false);
}

static void test_bounce_shorter_than_debounce_is_filtered() {
  Bench b;
  b.hold(kPointLeft, 20);
  b.hold(0, 100);
  TEST_ASSERT_EQUAL(0, b.events.size());
}

static void test_bounce_during_press_is_filtered() {
  Bench b;
  b.hold(kPointLeft, 100);
  b.hold(0, 20);
  b.hold(kPointLeft, 100);
  TEST_ASSERT_EQUAL(1, b.events.size());
}

static void test_foul_buttons_issue_foul_commands() {
  Bench b;
  b.press(kFoulLeft);
  b.press(kFoulRight);
  TEST_ASSERT_EQUAL(2, b.events.size());
  expectEvent(b, 0, Command::FoulLeft, false);
  expectEvent(b, 1, Command::FoulRight, false);
}

static void test_just_pressed_reports_each_registered_press_once() {
  Buttons buttons;
  InputEvent out[kButtonCount];
  uint8_t seen = 0;
  int polls = 0;
  for (uint32_t now = 0; now < 200; now += 10) {
    buttons.poll(kReset | kPointLeft, now, out);
    if (buttons.justPressed()) {
      seen |= buttons.justPressed();
      polls++;
    }
  }
  TEST_ASSERT_EQUAL(kReset | kPointLeft, seen);
  TEST_ASSERT_EQUAL(1, polls);
}

static void test_repeat_on_same_button_is_ignored_within_guard() {
  Bench b;
  b.press(kPointLeft);
  b.press(kPointLeft);
  TEST_ASSERT_EQUAL(2, b.events.size());
  expectEvent(b, 1, Command::PointLeft, true);
  b.hold(0, kRepeatGuardMs);
  b.press(kPointLeft);
  expectEvent(b, 2, Command::PointLeft, false);
}

static void test_guard_does_not_block_other_buttons() {
  Bench b;
  b.press(kPointLeft);
  b.press(kPointRight);
  expectEvent(b, 1, Command::PointRight, false);
}

static void test_both_points_pressed_together() {
  Bench b;
  b.press(kPointLeft | kPointRight);
  TEST_ASSERT_EQUAL(2, b.events.size());
  // Events come in pin order.
  expectEvent(b, 0, Command::PointLeft, false);
  expectEvent(b, 1, Command::PointRight, false);
}

static void test_undo_fires_on_press_and_repeats_without_guard() {
  Bench b;
  b.hold(kUndo, 6000);
  b.hold(0, 100);
  b.press(kUndo);
  TEST_ASSERT_EQUAL(2, b.events.size());
  expectEvent(b, 0, Command::Undo, false);
  expectEvent(b, 1, Command::Undo, false);
}

static void test_brightness_fires_on_each_press() {
  Bench b;
  b.press(kBrightness);
  b.press(kBrightness);
  TEST_ASSERT_EQUAL(2, b.events.size());
  expectEvent(b, 0, Command::Brightness, false);
  expectEvent(b, 1, Command::Brightness, false);
}

static void test_reset_released_before_hold_does_nothing() {
  Bench b;
  const uint32_t held = kResetHoldMs - 500;
  b.hold(kReset, held);
  TEST_ASSERT_TRUE(b.buttons.resetPending());
  TEST_ASSERT_UINT32_WITHIN(kDebounceMs + 10, held, b.buttons.resetHeldMs(b.now));
  b.hold(0, 100);
  TEST_ASSERT_EQUAL(0, b.events.size());
  TEST_ASSERT_FALSE(b.buttons.resetPending());
}

static void test_reset_held_fires_once() {
  Bench b;
  b.hold(kReset, 2 * kResetHoldMs);
  TEST_ASSERT_FALSE(b.buttons.resetPending());
  b.hold(0, 100);
  TEST_ASSERT_EQUAL(1, b.events.size());
  expectEvent(b, 0, Command::Reset, false);
}

static void test_points_still_fire_while_reset_is_held() {
  Bench b;
  b.hold(kReset, kResetHoldMs / 2);
  b.hold(kReset | kPointLeft, 100);
  TEST_ASSERT_EQUAL(1, b.events.size());
  expectEvent(b, 0, Command::PointLeft, false);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_point_fires_on_press_once);
  RUN_TEST(test_bounce_shorter_than_debounce_is_filtered);
  RUN_TEST(test_bounce_during_press_is_filtered);
  RUN_TEST(test_foul_buttons_issue_foul_commands);
  RUN_TEST(test_just_pressed_reports_each_registered_press_once);
  RUN_TEST(test_repeat_on_same_button_is_ignored_within_guard);
  RUN_TEST(test_guard_does_not_block_other_buttons);
  RUN_TEST(test_both_points_pressed_together);
  RUN_TEST(test_undo_fires_on_press_and_repeats_without_guard);
  RUN_TEST(test_brightness_fires_on_each_press);
  RUN_TEST(test_reset_released_before_hold_does_nothing);
  RUN_TEST(test_reset_held_fires_once);
  RUN_TEST(test_points_still_fire_while_reset_is_held);
  return UNITY_END();
}
