#pragma once

#include "core/sim/action.h"
#include "core/state/game_state.h"

namespace xiuxian::engine {

class InputMapper {
 public:
  xiuxian::core::Action Poll(const xiuxian::core::GameState& state) const;
};

}  // namespace xiuxian::engine

