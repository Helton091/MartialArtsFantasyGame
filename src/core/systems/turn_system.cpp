#include "core/systems/turn_system.h"

#include <algorithm>

#include "core/systems/cultivation_system.h"
#include "core/systems/combat_system.h"
#include "core/systems/movement_system.h"
#include "core/systems/spell_system.h"

namespace xiuxian::core {

static bool HasMovementInFaction(const GameState& state, const int faction) {
  for (const auto& u : state.units) {
    if (!u.IsAlive()) {
      continue;
    }
    if (u.faction != faction) {
      continue;
    }
    if (u.stats.yi_dong_li > 0) {
      return true;
    }
  }
  return false;
}

static void RefillFactionMovement(GameState& state, const int faction) {
  for (auto& u : state.units) {
    if (!u.IsAlive()) {
      continue;
    }
    if (u.faction != faction) {
      continue;
    }
    if (u.IsDying()) {
      u.stats.yi_dong_li = 0;
      continue;
    }
    u.stats.yi_dong_li = u.stats.yi_dong_li_max;
  }
}

static int FindNextUnitWithMovement(const GameState& state, const int faction, const int start_index) {
  const int n = static_cast<int>(state.units.size());
  if (n <= 0) {
    return -1;
  }
  for (int step = 1; step <= n; ++step) {
    const int idx = (start_index + step) % n;
    const auto& u = state.units[idx];
    if (!u.IsAlive()) {
      continue;
    }
    if (u.faction != faction) {
      continue;
    }
    if (u.stats.yi_dong_li <= 0) {
      continue;
    }
    return idx;
  }
  return -1;
}

static int FindAnyUnitInFaction(const GameState& state, const int faction) {
  for (int i = 0; i < static_cast<int>(state.units.size()); ++i) {
    const auto& u = state.units[i];
    if (u.IsAlive() && u.faction == faction) {
      return i;
    }
  }
  return -1;
}

static void SwitchFactionTurn(GameState& state) {
  state.turn.active_faction = (state.turn.active_faction == 0) ? 1 : 0;

  std::string trib_msg;
  ResolveTribulationsForFaction(state, state.turn.active_faction, trib_msg);

  RefillFactionMovement(state, state.turn.active_faction);
  const int pick = FindNextUnitWithMovement(state, state.turn.active_faction, state.turn.active_unit_index);
  state.turn.active_unit_index = (pick != -1) ? pick : FindAnyUnitInFaction(state, state.turn.active_faction);
  ++state.turn.turn_number;

  const UnitState* au = state.ActiveUnit();
  std::string msg = au ? ("轮到 " + au->name) : "轮到未知单位";
  if (!trib_msg.empty()) {
    msg = trib_msg + "；" + msg;
  }
  state.turn.last_event_message = std::move(msg);
}

static void RegenerateAfterTurn(GameState& state) {
  for (auto& u : state.units) {
    if (!u.IsAlive()) {
      continue;
    }
    if (u.shield_turns > 0) {
      u.shield_turns = std::max(0, u.shield_turns - 1);
      if (u.shield_turns == 0) {
        u.shield = 0;
      }
    }
    if (u.qi_shield_active) {
      const int tier = std::clamp(u.qi_shield_tier, 1, 3);
      const int lv = std::max(1, u.level);
      const int cost = tier * (2 + lv / 5);
      if (u.stats.zhen_yuan >= cost) {
        u.stats.zhen_yuan -= cost;
      } else {
        u.qi_shield_active = false;
        u.qi_shield_tier = 0;
      }
    }
    const int hp_regen = std::max(1, u.stats.qi_xue_max / 30);
    const int zy_regen = std::max(1, u.stats.zhen_yuan_max / 12);
    u.stats.qi_xue = std::min(u.stats.qi_xue_max, u.stats.qi_xue + hp_regen);
    u.stats.zhen_yuan = std::min(u.stats.zhen_yuan_max, u.stats.zhen_yuan + zy_regen);
  }
}

static void ResolveDyingAfterFactionTurn(GameState& state, const int ended_faction, std::string& out_message) {
  out_message.clear();

  bool any_death = false;
  for (auto& u : state.units) {
    if (!u.IsAlive()) {
      continue;
    }
    if (u.faction != ended_faction) {
      continue;
    }
    if (u.dying_turns <= 0) {
      continue;
    }

    if (u.stats.qi_xue > 0) {
      u.dying_turns = 0;
      continue;
    }

    u.dying_turns = std::max(0, u.dying_turns - 1);
    if (u.dying_turns == 0 && u.stats.qi_xue <= 0) {
      u.dead = true;
      u.stats.yi_dong_li = 0;
      any_death = true;
      if (!out_message.empty()) {
        out_message += "；";
      }
      out_message += u.name + " 身死道消";
    }
  }

  if (!any_death) {
    return;
  }

  int alive_count = 0;
  int last_alive = -1;
  for (int i = 0; i < static_cast<int>(state.units.size()); ++i) {
    if (state.units[i].IsAlive()) {
      ++alive_count;
      last_alive = i;
    }
  }
  if (alive_count <= 1) {
    state.game_over = true;
    state.winner_unit_index = last_alive;
  }

  state.RebuildOccupancy();
}

void EndTurn(GameState& state) {
  if (state.units.empty()) {
    state.turn.active_unit_index = 0;
    state.turn.last_event_message.clear();
    return;
  }

  RegenerateAfterTurn(state);
  std::string dying_msg;
  ResolveDyingAfterFactionTurn(state, state.turn.active_faction, dying_msg);
  if (state.game_over) {
    state.turn.last_event_message = dying_msg.empty() ? "对局结束" : dying_msg;
    return;
  }
  SwitchFactionTurn(state);
  if (!dying_msg.empty()) {
    state.turn.last_event_message = dying_msg + "；" + state.turn.last_event_message;
  }
}

ActionResult ApplyAction(GameState& state, const Action& action) {
  if (action.type == ActionType::None) {
    return {false, ""};
  }

  if (action.type == ActionType::Reset) {
    return {true, "重置请求由App层处理"};
  }

  if (state.game_over) {
    return {false, "对局已结束"};
  }

  int u = state.turn.active_unit_index;
  if (u < 0 || u >= static_cast<int>(state.units.size())) {
    return {false, "无效行动方"};
  }

  if (!state.units[u].IsAlive()) {
    const int pick = FindNextUnitWithMovement(state, state.turn.active_faction, u);
    if (pick != -1) {
      state.turn.active_unit_index = pick;
      u = pick;
    } else {
      EndTurn(state);
    }
    return {false, "行动方已倒地，跳过回合"};
  }

  if (!HasMovementInFaction(state, state.turn.active_faction)) {
    EndTurn(state);
    return {true, "本方移动力耗尽；" + state.turn.last_event_message};
  }

  if ((action.type == ActionType::Move || action.type == ActionType::Attack || action.type == ActionType::Cultivate ||
       action.type == ActionType::Tribulation || action.type == ActionType::CastBaseSpell || action.type == ActionType::LearnSkill ||
       action.type == ActionType::LearnMenuConfirm) &&
      state.units[u].stats.yi_dong_li <= 0) {
    const int pick = FindNextUnitWithMovement(state, state.turn.active_faction, u);
    if (pick != -1) {
      state.turn.active_unit_index = pick;
      u = pick;
    }
  }

  auto AfterSpend = [&](const std::string& base_message) -> ActionResult {
    if (state.game_over) {
      return {true, base_message};
    }
    if (!HasMovementInFaction(state, state.turn.active_faction)) {
      EndTurn(state);
      return {true, base_message + "；本方移动力耗尽；" + state.turn.last_event_message};
    }
    if (state.units[u].stats.yi_dong_li <= 0) {
      const int pick = FindNextUnitWithMovement(state, state.turn.active_faction, u);
      if (pick != -1) {
        state.turn.active_unit_index = pick;
        return {true, base_message + "；轮到 " + state.units[pick].name};
      }
      EndTurn(state);
      return {true, base_message + "；本方移动力耗尽；" + state.turn.last_event_message};
    }
    return {true, base_message};
  };

  switch (action.type) {
    case ActionType::QiShieldSetTier: {
      UnitState& uu = state.units[u];
      if (!uu.qi_shield_active) {
        return {false, ""};
      }
      const int tier = std::clamp(action.value, 1, 3);
      uu.qi_shield_tier = tier;
      const int red = QiShieldDamageReduction(uu);
      return {true, uu.name + " 将气盾术调为档位" + std::to_string(tier) + "（减伤" + std::to_string(red) + "）"};
    }
    case ActionType::LearnMenuToggle: {
      state.turn.learn_menu_open = !state.turn.learn_menu_open;
      if (state.turn.learn_menu_open) {
        state.turn.learn_tag_filter = 0;
        state.turn.learn_element_filter = -1;
        state.turn.learn_selected_index = 0;
        return {true, "学习技能"};
      }
      return {true, ""};
    }
    case ActionType::LearnMenuSelectDelta: {
      if (!state.turn.learn_menu_open) {
        return {false, ""};
      }
      const UnitState& uu = state.units[u];
      const auto list = GetLearnableSkills(uu, state.turn.learn_tag_filter, state.turn.learn_element_filter);
      if (list.empty()) {
        state.turn.learn_selected_index = 0;
        return {false, ""};
      }
      state.turn.learn_selected_index = std::clamp(state.turn.learn_selected_index + action.value, 0, static_cast<int>(list.size()) - 1);
      return {true, ""};
    }
    case ActionType::LearnMenuTagDelta: {
      if (!state.turn.learn_menu_open) {
        return {false, ""};
      }
      const std::uint32_t tags[] = {0u, SkillTag_Attack, SkillTag_Heal, SkillTag_Defense};
      int idx = 0;
      for (int i = 0; i < 4; ++i) {
        if (state.turn.learn_tag_filter == tags[i]) {
          idx = i;
          break;
        }
      }
      idx = (idx + (action.value >= 0 ? 1 : -1)) % 4;
      if (idx < 0) {
        idx += 4;
      }
      state.turn.learn_tag_filter = tags[idx];
      state.turn.learn_selected_index = 0;
      return {true, ""};
    }
    case ActionType::LearnMenuElementDelta: {
      if (!state.turn.learn_menu_open) {
        return {false, ""};
      }
      const int elems[] = {-1, 0, 1, 2, 3, 4, 5};
      int idx = 0;
      for (int i = 0; i < 7; ++i) {
        if (state.turn.learn_element_filter == elems[i]) {
          idx = i;
          break;
        }
      }
      idx = (idx + (action.value >= 0 ? 1 : -1)) % 7;
      if (idx < 0) {
        idx += 7;
      }
      state.turn.learn_element_filter = elems[idx];
      state.turn.learn_selected_index = 0;
      return {true, ""};
    }
    case ActionType::LearnMenuConfirm: {
      if (!state.turn.learn_menu_open) {
        return {false, ""};
      }
      const UnitState& uu = state.units[u];
      const auto list = GetLearnableSkills(uu, state.turn.learn_tag_filter, state.turn.learn_element_filter);
      if (list.empty()) {
        return {false, "无可学习技能"};
      }
      const int idx = std::clamp(state.turn.learn_selected_index, 0, static_cast<int>(list.size()) - 1);
      const int skill_id = list[idx];
      const LearnSkillResult r = LearnSkill(state, u, skill_id);
      if (!r.learned) {
        return {false, r.message};
      }
      state.turn.learn_menu_open = false;
      return AfterSpend(r.message);
    }
    case ActionType::Move: {
      const MoveResult r = TryMove(state, u, action.dx, action.dy);
      if (!r.moved) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::Attack: {
      const AttackResult r = TryAttack(state, u);
      if (!r.attacked) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::CastBaseSpell: {
      const SpellCastResult r = CastBaseSpell(state, u);
      if (!r.casted) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::CycleSkill: {
      const int delta = (action.value == 0) ? 1 : action.value;
      const CycleSkillResult r = CycleSkill(state.units[u], delta);
      return {r.cycled, r.message};
    }
    case ActionType::LearnSkill: {
      const LearnSkillResult r = LearnSkill(state, u, action.value);
      if (!r.learned) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::Cultivate: {
      const CultivateResult r = Cultivate(state, u);
      if (!r.cultivated) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::Tribulation: {
      const TribulationSelectResult r = StartTribulation(state, u);
      if (!r.selected) {
        return {false, r.message};
      }
      return AfterSpend(r.message);
    }
    case ActionType::EndTurn: {
      EndTurn(state);
      return {true, state.turn.last_event_message.empty() ? "轮到未知单位" : state.turn.last_event_message};
    }
    case ActionType::None:
    case ActionType::Reset:
    default:
      return {false, ""};
  }
}

}  // namespace xiuxian::core

