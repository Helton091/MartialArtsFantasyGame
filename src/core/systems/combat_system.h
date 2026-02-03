#pragma once

#include <string>

#include "core/state/game_state.h"

namespace xiuxian::core {

struct AttackResult {
  bool attacked{};
  std::string message;
};

AttackResult TryAttack(GameState& state, int attacker_index);

}  // namespace xiuxian::core

