#pragma once

#include <string>

namespace xiuxian::core {

enum class ActionType {
  None,
  Move,
  Attack,
  CastBaseSpell,
  CycleSkill,
  LearnSkill,
  LearnMenuToggle,
  LearnMenuSelectDelta,
  LearnMenuTagDelta,
  LearnMenuElementDelta,
  LearnMenuConfirm,
  QiShieldSetTier,
  Cultivate,
  Tribulation,
  EndTurn,
  Reset,
};

struct Action {
  ActionType type{ActionType::None};
  int dx{};
  int dy{};
  int value{};
};

struct ActionResult {
  bool applied{};
  std::string message;
};

}  // namespace xiuxian::core

