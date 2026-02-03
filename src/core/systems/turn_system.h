#pragma once

#include "core/sim/action.h"
#include "core/state/game_state.h"

namespace xiuxian::core {

void EndTurn(GameState& state);
ActionResult ApplyAction(GameState& state, const Action& action);

}  // namespace xiuxian::core

