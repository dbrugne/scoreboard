#include <unity.h>

#include <initializer_list>

#include "animations.h"
#include "layout.h"

using namespace sb;

void setUp() {}
void tearDown() {}

static Score score(int leftPoints, int leftFouls, int rightPoints, int rightFouls) {
  Score s;
  s.of(Team::Left).points = static_cast<uint8_t>(leftPoints);
  s.of(Team::Left).fouls = static_cast<uint8_t>(leftFouls);
  s.of(Team::Right).points = static_cast<uint8_t>(rightPoints);
  s.of(Team::Right).fouls = static_cast<uint8_t>(rightFouls);
  return s;
}

static void test_point_calls_for_a_point_animation() {
  AnimationKind kind;
  Team team;
  TEST_ASSERT_TRUE(animationFor(Action::PointRight, score(3, 0, 2, 0), score(3, 0, 3, 0), kind, team));
  TEST_ASSERT_TRUE(kind == AnimationKind::Point);
  TEST_ASSERT_TRUE(team == Team::Right);
}

static void test_foul_calls_for_a_foul_animation() {
  AnimationKind kind;
  Team team;
  TEST_ASSERT_TRUE(animationFor(Action::FoulLeft, score(3, 1, 2, 0), score(3, 2, 2, 0), kind, team));
  TEST_ASSERT_TRUE(kind == AnimationKind::Foul);
  TEST_ASSERT_TRUE(team == Team::Left);
}

static void test_third_foul_calls_for_the_opponents_point_animation() {
  AnimationKind kind;
  Team team;
  TEST_ASSERT_TRUE(animationFor(Action::FoulLeft, score(3, 2, 2, 0), score(3, 0, 3, 0), kind, team));
  TEST_ASSERT_TRUE(kind == AnimationKind::Point);
  TEST_ASSERT_TRUE(team == Team::Right);
}

static void test_third_foul_without_penalty_point_calls_for_no_animation() {
  AnimationKind kind;
  Team team;
  TEST_ASSERT_FALSE(animationFor(Action::FoulLeft, score(3, 2, kMaxPoints, 0), score(3, 0, kMaxPoints, 0), kind, team));
}

static void test_animation_counts() {
  TEST_ASSERT_EQUAL(14, animationCount(AnimationKind::Point));
  TEST_ASSERT_EQUAL(8, animationCount(AnimationKind::Foul));
}

// Checked for both teams, with one and two digits: a frame mirrored the wrong way would differ.
static void test_every_animation_ends_on_the_new_score() {
  static Canvas frame, expected;
  for (Team team : {Team::Left, Team::Right}) {
    for (int points : {3, 9, 14}) {
      for (AnimationKind kind : {AnimationKind::Point, AnimationKind::Foul}) {
        Score before = score(points, 1, 12, 1);
        if (team == Team::Right) before = score(12, 1, points, 1);
        Score after = before;
        if (kind == AnimationKind::Point) after.of(team).points++;
        else after.of(team).fouls++;
        drawScore(expected, after);
        for (size_t i = 0; i < animationCount(kind); i++) {
          startAnimation(kind, i, team, before, after);
          drawAnimation(frame, animationInfo(kind, i).durationMs);
          TEST_ASSERT_EQUAL_MEMORY_MESSAGE(expected.pixels, frame.pixels, sizeof(frame.pixels), animationInfo(kind, i).id);
        }
      }
    }
  }
}

// Every animation draws something other than the score before at some point of its run.
static void test_every_animation_changes_the_picture() {
  static Canvas frame, first;
  for (AnimationKind kind : {AnimationKind::Point, AnimationKind::Foul}) {
    const Score before = score(9, 1, 19, 0);
    const Score after = kind == AnimationKind::Point ? score(10, 1, 19, 0) : score(9, 2, 19, 0);
    for (size_t i = 0; i < animationCount(kind); i++) {
      startAnimation(kind, i, Team::Left, before, after);
      const uint32_t duration = animationInfo(kind, i).durationMs;
      drawAnimation(first, 0);
      bool moved = false;
      for (uint32_t t = 40; t <= duration; t += 40) {
        drawAnimation(frame, t);
        for (int p = 0; p < kCanvasWidth * kCanvasHeight && !moved; p++) moved = frame.pixels[p] != first.pixels[p];
      }
      TEST_ASSERT_TRUE_MESSAGE(moved, animationInfo(kind, i).id);
    }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_point_calls_for_a_point_animation);
  RUN_TEST(test_foul_calls_for_a_foul_animation);
  RUN_TEST(test_third_foul_calls_for_the_opponents_point_animation);
  RUN_TEST(test_third_foul_without_penalty_point_calls_for_no_animation);
  RUN_TEST(test_animation_counts);
  RUN_TEST(test_every_animation_ends_on_the_new_score);
  RUN_TEST(test_every_animation_changes_the_picture);
  return UNITY_END();
}
