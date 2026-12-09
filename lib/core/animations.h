#pragma once

#include <cstddef>

#include "canvas.h"
#include "match.h"

namespace sb {

// Point: a team gains a point. Foul: one of a team's foul circles fills.
enum class AnimationKind : uint8_t { Point, Foul };

struct AnimationInfo {
  const char* id;
  const char* name;
  uint32_t durationMs;
};

// Tells which kind of animation an accepted action calls for, and for which team. Returns false
// when it calls for none: a third foul against a team whose opponent already has the maximum score.
bool animationFor(Action action, const Score& before, const Score& after, AnimationKind& kind, Team& team);

size_t animationCount(AnimationKind kind);
const AnimationInfo& animationInfo(AnimationKind kind, size_t index);

// Sets the stage for one animation, between the scores before and after the action.
void startAnimation(AnimationKind kind, size_t index, Team team, const Score& before, const Score& after);
// The started animation as it stands elapsedMs after its start: the score after, once its duration has passed.
// The same elapsedMs always gives the same picture.
void drawAnimation(Canvas& canvas, uint32_t elapsedMs);

}  // namespace sb
