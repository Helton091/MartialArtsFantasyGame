#pragma once

#include <string>

#include "core/state/game_state.h"

namespace xiuxian::core {

struct MoveResult {
  bool moved{};
  std::string message;
};

MoveResult TryMove(GameState& state, int unit_index, int dx, int dy);

}  // namespace xiuxian::core

