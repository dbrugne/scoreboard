#include "match.h"

namespace sb {

namespace {

constexpr uint8_t kActionCount = 4;

// Returns false when the action leaves the score unchanged.
bool play(Score& score, Action action) {
  const Team team = teamOf(action);
  if (!isFoul(action)) {
    if (score.of(team).points >= kMaxPoints) return false;
    score.of(team).points++;
    return true;
  }
  if (score.of(team).fouls + 1 < kFoulsPerPenalty) {
    score.of(team).fouls++;
    return true;
  }
  // The foul that gives the penalty point, refused when the other team cannot take it.
  TeamScore& other = score.of(opponent(team));
  if (other.points >= kMaxPoints) return false;
  score.of(team).fouls = 0;
  other.points++;
  return true;
}

}  // namespace

bool Match::apply(Action action) {
  if (size_ == kCapacity) return false;
  Score current = score();
  if (!play(current, action)) return false;
  actions_[size_++] = static_cast<uint8_t>(action);
  return true;
}

bool Match::undo() {
  if (size_ == 0) return false;
  size_--;
  return true;
}

Score Match::score() const {
  Score score;
  for (size_t i = 0; i < size_; i++) play(score, static_cast<Action>(actions_[i]));
  return score;
}

void Match::load(const uint8_t* data, size_t size) {
  size_ = 0;
  for (size_t i = 0; i < size && i < kCapacity && data[i] < kActionCount; i++) {
    actions_[size_++] = data[i];
  }
}

}  // namespace sb
