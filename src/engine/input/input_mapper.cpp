#include "engine/input/input_mapper.h"

#include "raylib.h"

namespace xiuxian::engine {

xiuxian::core::Action InputMapper::Poll(const xiuxian::core::GameState& state) const {
  using xiuxian::core::Action;
  using xiuxian::core::ActionType;

  if (IsKeyPressed(KEY_R)) {
    return {ActionType::Reset, 0, 0};
  }

  if (state.turn.learn_menu_open) {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X)) {
      return {ActionType::LearnMenuToggle, 0, 0};
    }
    if (IsKeyPressed(KEY_ENTER)) {
      return {ActionType::LearnMenuConfirm, 0, 0};
    }
    if (IsKeyPressed(KEY_UP)) {
      return {ActionType::LearnMenuSelectDelta, 0, 0, -1};
    }
    if (IsKeyPressed(KEY_DOWN)) {
      return {ActionType::LearnMenuSelectDelta, 0, 0, 1};
    }
    if (IsKeyPressed(KEY_LEFT)) {
      return {ActionType::LearnMenuTagDelta, 0, 0, -1};
    }
    if (IsKeyPressed(KEY_RIGHT)) {
      return {ActionType::LearnMenuTagDelta, 0, 0, 1};
    }
    if (IsKeyPressed(KEY_W)) {
      return {ActionType::LearnMenuElementDelta, 0, 0, -1};
    }
    if (IsKeyPressed(KEY_S)) {
      return {ActionType::LearnMenuElementDelta, 0, 0, 1};
    }
    return {};
  }

  const xiuxian::core::UnitState* au = state.ActiveUnit();
  if (au != nullptr && au->qi_shield_active) {
    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) {
      return {ActionType::QiShieldSetTier, 0, 0, 1};
    }
    if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
      return {ActionType::QiShieldSetTier, 0, 0, 2};
    }
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) {
      return {ActionType::QiShieldSetTier, 0, 0, 3};
    }
  }

  if (IsKeyPressed(KEY_ENTER)) {
    return {ActionType::EndTurn, 0, 0};
  }
  if (IsKeyPressed(KEY_C)) {
    return {ActionType::Cultivate, 0, 0};
  }
  if (IsKeyPressed(KEY_T)) {
    return {ActionType::Tribulation, 0, 0};
  }
  if (IsKeyPressed(KEY_X)) {
    return {ActionType::CastBaseSpell, 0, 0};
  }
  if (IsKeyPressed(KEY_Z)) {
    return {ActionType::CycleSkill, 0, 0, 1};
  }
  if (IsKeyPressed(KEY_L)) {
    return {ActionType::LearnMenuToggle, 0, 0};
  }
  if (IsKeyPressed(KEY_SPACE)) {
    return {ActionType::Attack, 0, 0};
  }
  if (IsKeyPressed(KEY_UP)) {
    return {ActionType::Move, 0, -1};
  }
  if (IsKeyPressed(KEY_DOWN)) {
    return {ActionType::Move, 0, 1};
  }
  if (IsKeyPressed(KEY_LEFT)) {
    return {ActionType::Move, -1, 0};
  }
  if (IsKeyPressed(KEY_RIGHT)) {
    return {ActionType::Move, 1, 0};
  }

  return {};
}

}  // namespace xiuxian::engine

