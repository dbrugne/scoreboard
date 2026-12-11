#include <unity.h>

#include "match.h"

using namespace sb;

void setUp() {}
void tearDown() {}

static void expectScore(const Match& m, int lp, int lf, int rp, int rf) {
  const Score s = m.score();
  TEST_ASSERT_EQUAL(lp, s.of(Team::Left).points);
  TEST_ASSERT_EQUAL(lf, s.of(Team::Left).fouls);
  TEST_ASSERT_EQUAL(rp, s.of(Team::Right).points);
  TEST_ASSERT_EQUAL(rf, s.of(Team::Right).fouls);
}

static void test_points_and_fouls() {
  Match m;
  m.apply(Action::PointLeft);
  m.apply(Action::PointRight);
  m.apply(Action::PointRight);
  m.apply(Action::FoulLeft);
  expectScore(m, 1, 1, 2, 0);
}

static void test_third_foul_gives_opponent_a_point_and_clears_fouls() {
  Match m;
  for (int i = 0; i < 3; i++) m.apply(Action::FoulLeft);
  expectScore(m, 0, 0, 1, 0);
}

static void test_undo_of_third_foul_reverts_foul_and_point_together() {
  Match m;
  for (int i = 0; i < 3; i++) m.apply(Action::FoulRight);
  TEST_ASSERT_TRUE(m.undo());
  expectScore(m, 0, 0, 0, 2);
}

static void test_undo_walks_back_the_history() {
  Match m;
  m.apply(Action::PointLeft);
  m.apply(Action::FoulRight);
  TEST_ASSERT_TRUE(m.undo());
  TEST_ASSERT_TRUE(m.undo());
  TEST_ASSERT_FALSE(m.undo());
  expectScore(m, 0, 0, 0, 0);
}

static void test_new_match_clears_score_and_history() {
  Match m;
  m.apply(Action::PointLeft);
  m.apply(Action::FoulRight);
  m.reset();
  expectScore(m, 0, 0, 0, 0);
  TEST_ASSERT_FALSE(m.undo());
}

static void test_points_are_capped_and_capped_points_are_not_recorded() {
  Match m;
  for (int i = 0; i < kMaxPoints; i++) TEST_ASSERT_TRUE(m.apply(Action::PointLeft));
  TEST_ASSERT_FALSE(m.apply(Action::PointLeft));
  TEST_ASSERT_EQUAL(kMaxPoints, m.size());
  expectScore(m, kMaxPoints, 0, 0, 0);
}

static void test_third_foul_is_ignored_when_opponent_has_maximum_points() {
  Match m;
  for (int i = 0; i < kMaxPoints; i++) m.apply(Action::PointLeft);
  TEST_ASSERT_TRUE(m.apply(Action::FoulRight));
  TEST_ASSERT_TRUE(m.apply(Action::FoulRight));
  TEST_ASSERT_FALSE(m.apply(Action::FoulRight));
  TEST_ASSERT_EQUAL(kMaxPoints + 2, m.size());
  expectScore(m, kMaxPoints, 0, 0, 2);
}

static void test_full_match_drops_actions() {
  // No sequence of commands fills the history: a full one comes only from a stored match.
  uint8_t image[Match::kCapacity];
  for (uint8_t& action : image) action = static_cast<uint8_t>(Action::FoulLeft);
  Match m;
  m.load(image, sizeof(image));
  TEST_ASSERT_EQUAL(Match::kCapacity, m.size());
  TEST_ASSERT_FALSE(m.apply(Action::PointLeft));
}

static void test_persisted_image_restores_score_and_history() {
  Match m;
  m.apply(Action::PointLeft);
  m.apply(Action::FoulRight);
  m.apply(Action::PointRight);

  Match restored;
  restored.load(m.data(), m.size());
  expectScore(restored, 1, 0, 1, 1);
  restored.undo();
  expectScore(restored, 1, 0, 0, 1);
}

static void test_load_stops_at_corrupted_byte() {
  const uint8_t image[] = {0, 1, 0xFF, 0};
  Match m;
  m.load(image, sizeof(image));
  expectScore(m, 1, 0, 1, 0);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_points_and_fouls);
  RUN_TEST(test_third_foul_gives_opponent_a_point_and_clears_fouls);
  RUN_TEST(test_undo_of_third_foul_reverts_foul_and_point_together);
  RUN_TEST(test_undo_walks_back_the_history);
  RUN_TEST(test_new_match_clears_score_and_history);
  RUN_TEST(test_points_are_capped_and_capped_points_are_not_recorded);
  RUN_TEST(test_third_foul_is_ignored_when_opponent_has_maximum_points);
  RUN_TEST(test_full_match_drops_actions);
  RUN_TEST(test_persisted_image_restores_score_and_history);
  RUN_TEST(test_load_stops_at_corrupted_byte);
  return UNITY_END();
}
