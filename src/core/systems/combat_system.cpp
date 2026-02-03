#include "core/systems/combat_system.h"

#include <algorithm>

#include "core/derivation/siphash24.h"

namespace xiuxian::core {

static int ComputeDamage(const UnitState& attacker, const UnitState& defender) {
  return std::max(1, attacker.stats.gong - defender.stats.fang / 2);
}

static std::uint64_t RollU64(const GameState& state, const UnitState& a, const UnitState& t, const char* tag) {
  const std::string msg = std::string("combat|") + std::to_string(state.turn.turn_number) + "|" + std::to_string(a.id) + "|" +
                          std::to_string(t.id) + "|" + tag;
  return SipHash24(reinterpret_cast<const std::uint8_t*>(msg.data()), msg.size(), state.derivation.k0, state.derivation.k1);
}

static int ApplyLevelDiffBonus(const int base_pct, const int self_level, const int opp_level) {
  const int per_level = 5;
  const int delta = std::clamp(self_level - opp_level, -20, 20);
  return std::clamp(base_pct + delta * per_level, 0, 90);
}

static bool EnterDyingIfNeeded(UnitState& u) {
  if (!u.IsAlive()) {
    return false;
  }
  if (u.stats.qi_xue > 0) {
    return false;
  }
  if (u.dying_turns > 0) {
    return false;
  }
  u.dying_turns = 1;
  u.stats.yi_dong_li = 0;
  return true;
}

AttackResult TryAttack(GameState& state, const int attacker_index) {
  if (state.game_over) {
    return {false, "对局已结束"};
  }
  if (attacker_index < 0 || attacker_index >= static_cast<int>(state.units.size())) {
    return {false, "无效单位"};
  }

  UnitState& a = state.units[attacker_index];
  if (!a.IsAlive()) {
    return {false, "单位已倒地"};
  }
  if (a.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  if (a.stats.yi_dong_li <= 0) {
    return {false, "移动力不足"};
  }

  const GridPos dirs[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  for (const auto& d : dirs) {
    const GridPos p{a.pos.x + d.x, a.pos.y + d.y};
    const int target_index = state.UnitIndexAt(p);
    if (target_index == -1 || target_index == attacker_index) {
      continue;
    }
    UnitState& t = state.units[target_index];
    if (!t.IsAlive()) {
      continue;
    }

    a.stats.yi_dong_li -= 1;

    bool delayed = false;
    if (t.pending_du_jie) {
      t.du_jie_wait_turns = std::max(1, t.du_jie_wait_turns + 1);
      delayed = true;
    }

    const int dodge_roll = static_cast<int>(RollU64(state, a, t, "dodge") % 100ULL);
    const int eff_dodge = ApplyLevelDiffBonus(t.stats.shan_bi, t.level, a.level);
    if (dodge_roll < eff_dodge) {
      state.RebuildOccupancy();
      std::string msg = a.name + " 攻击 " + t.name + "，被闪避";
      if (delayed) {
        msg += "，渡劫受扰，顺延一回合";
      }
      return {true, msg};
    }

    int dmg = ComputeDamage(a, t);
    const int crit_roll = static_cast<int>(RollU64(state, a, t, "crit") % 100ULL);
    const int eff_crit = ApplyLevelDiffBonus(a.stats.bao_ji, a.level, t.level);
    const bool crit = crit_roll < eff_crit;
    if (crit) {
      dmg *= 2;
    }

    const int hp_dmg = ApplyDamage(t, dmg);
    const bool dying_now = (t.stats.qi_xue <= 0) ? EnterDyingIfNeeded(t) : false;
    state.RebuildOccupancy();

    std::string msg = a.name + " 攻击 " + t.name + (crit ? "（暴击）" : "") + "，造成 " + std::to_string(hp_dmg) + " 点伤害";
    if (delayed) {
      msg += "，渡劫受扰，顺延一回合";
    }
    if (dying_now) {
      msg += "，" + t.name + " 进入濒死";
    }

    return {true, msg};
  }

  return {false, "四邻无可攻击目标"};
}

}  // namespace xiuxian::core

