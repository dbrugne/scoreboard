#pragma once

#include <cstddef>
#include <cstdint>

namespace sb {

enum class Team : uint8_t { Left, Right };

constexpr Team opponent(Team team) { return team == Team::Left ? Team::Right : Team::Left; }

// Values are persisted in flash: never renumber.
enum class Action : uint8_t { PointLeft, PointRight, FoulLeft, FoulRight };

constexpr Team teamOf(Action action) { return static_cast<Team>(static_cast<uint8_t>(action) & 1); }
constexpr bool isFoul(Action action) { return static_cast<uint8_t>(action) >= 2; }

constexpr uint8_t kMaxPoints = 19;
constexpr uint8_t kFoulsPerPenalty = 3;

struct TeamScore {
  uint8_t points = 0;
  uint8_t fouls = 0;
};

struct Score {
  TeamScore teams[2];
  TeamScore& of(Team team) { return teams[static_cast<uint8_t>(team)]; }
  const TeamScore& of(Team team) const { return teams[static_cast<uint8_t>(team)]; }
};

// A match is the ordered list of its actions; the score is derived by replaying it.
// The list is also the undo history and the image persisted to flash.
class Match {
 public:
  static constexpr size_t kCapacity = 255;

  // Returns false when the action is dropped: it would not change the score, or the list is full.
  bool apply(Action action);
  // Removes the last action. Returns false when there is none.
  bool undo();
  void reset() { size_ = 0; }

  Score score() const;

  const uint8_t* data() const { return actions_; }
  size_t size() const { return size_; }
  // Restores a persisted image, keeping the longest valid prefix.
  void load(const uint8_t* data, size_t size);

 private:
  uint8_t actions_[kCapacity];
  size_t size_ = 0;
};

}  // namespace sb
