#pragma once

#include <string>

#include "core/state/game_state.h"

namespace xiuxian::core {

struct CultivateResult {
  bool cultivated{};
  std::string message;
};

struct TribulationSelectResult {
  bool selected{};
  std::string message;
};

void ResolveTribulationsForFaction(GameState& state, int faction, std::string& out_message);
int RequiredXiuLianForLevel(int level);

CultivateResult Cultivate(GameState& state, int unit_index);
TribulationSelectResult StartTribulation(GameState& state, int unit_index);

}  // namespace xiuxian::core

