#include "core/systems/cultivation_system.h"

#include <algorithm>
#include <cstdint>

#include "core/derivation/siphash24.h"

namespace xiuxian::core {

int RequiredXiuLianForLevel(const int level) {
  const int l = std::max(1, level);
  return 10 + 8 * l + 2 * l * l;
}

static std::uint64_t RollU64(const GameState& state, const UnitState& u, const char* tag) {
  const std::string msg = std::string("trib|") + std::to_string(state.turn.turn_number) + "|" + std::to_string(u.id) + "|" + tag;
  return SipHash24(reinterpret_cast<const std::uint8_t*>(msg.data()), msg.size(), state.derivation.k0, state.derivation.k1);
}

static int MapToRange(const std::uint64_t v, const int min_inclusive, const int max_inclusive) {
  const std::uint64_t span = static_cast<std::uint64_t>(max_inclusive - min_inclusive + 1);
  return min_inclusive + static_cast<int>(v % span);
}

static int LightningCount(const int level) {
  const int l = std::max(1, level);
  return 1 + l / 2;
}

static int LightningDamage(const GameState& state, const UnitState& u, const int strikes, const int strike_index) {
  const int level = std::max(1, u.level);
  if (level % 5 == 0) {
    const int n = level / 5;
    const std::int64_t numerator = static_cast<std::int64_t>(u.stats.qi_xue_max) * static_cast<std::int64_t>(1 + n);
    const int total = static_cast<int>((numerator + 1) / 2);
    const int per = (total + strikes - 1) / strikes;
    return std::max(1, per);
  }
  const int base_dmg = 10 + 5 * level;
  const std::string tag = "dmg#" + std::to_string(strike_index);
  const int var_dmg = MapToRange(RollU64(state, u, tag.c_str()), 0, 8 + 2 * level);
  return base_dmg + var_dmg;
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

static void ApplySuccessGrowth(UnitState& u) {
  const int level = std::max(1, u.level);

  const int hp_gain = 35 + 12 * level;
  u.stats.qi_xue_max += hp_gain;
  u.stats.qi_xue = std::min(u.stats.qi_xue_max, u.stats.qi_xue + hp_gain / 2);

  u.stats.gong += 4 + 2 * level;
  u.stats.fang += 1 + level;
  u.stats.mo_kang += 2 + level;
  u.stats.shan_bi = std::min(60, u.stats.shan_bi + (level % 2 == 0 ? 1 : 0));
  u.stats.bao_ji = std::min(60, u.stats.bao_ji + (level % 2 == 0 ? 1 : 0));

  const int zy_gain = 18 + 8 * level;
  u.stats.zhen_yuan_max += zy_gain;
  u.stats.zhen_yuan = std::min(u.stats.zhen_yuan_max, u.stats.zhen_yuan + zy_gain / 2);

  const int mv_gain = (level % 3 == 0) ? 1 : 0;
  u.stats.yi_dong_li_max += mv_gain;
  u.stats.yi_dong_li = std::min(u.stats.yi_dong_li_max, u.stats.yi_dong_li + mv_gain);

  auto bump = [](int& v, const int d) { v = std::clamp(v + d, 0, 100); };
  bump(u.stats.ling_gen.feng, 2);
  bump(u.stats.ling_gen.huo, 2);
  bump(u.stats.ling_gen.shui, 2);
  bump(u.stats.ling_gen.tu, 2);
  bump(u.stats.ling_gen.lei, 2);
  bump(u.stats.ling_gen.guang, 2);
  bump(u.stats.ling_gen.an, 2);
}

static void ApplyTitleBreakthroughGrowth(UnitState& u) {
  const int hp_bonus = std::max(1, u.stats.qi_xue_max / 2);
  u.stats.qi_xue_max += hp_bonus;
  u.stats.qi_xue = std::min(u.stats.qi_xue_max, u.stats.qi_xue + hp_bonus);

  const int zy_bonus = std::max(1, u.stats.zhen_yuan_max / 2);
  u.stats.zhen_yuan_max += zy_bonus;
  u.stats.zhen_yuan = std::min(u.stats.zhen_yuan_max, u.stats.zhen_yuan + zy_bonus);

  u.stats.gong += std::max(1, u.stats.gong / 2);
  u.stats.fang += std::max(1, u.stats.fang / 4);
  u.stats.mo_kang += std::max(0, u.stats.mo_kang / 4);

  u.stats.shan_bi = std::min(80, u.stats.shan_bi + 5);
  u.stats.bao_ji = std::min(80, u.stats.bao_ji + 5);

  u.stats.yi_dong_li_max += 1;
  u.stats.yi_dong_li = std::min(u.stats.yi_dong_li_max, u.stats.yi_dong_li + 1);
}

CultivateResult Cultivate(GameState& state, const int unit_index) {
  if (state.game_over) {
    return {false, "对局已结束"};
  }
  if (unit_index < 0 || unit_index >= static_cast<int>(state.units.size())) {
    return {false, "无效单位"};
  }
  UnitState& u = state.units[unit_index];
  if (!u.IsAlive()) {
    return {false, "单位已倒地"};
  }
  if (u.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  if (u.pending_du_jie) {
    return {false, "正在等待渡劫"};
  }
  if (u.stats.yi_dong_li <= 0) {
    return {false, "行动力不足"};
  }

  const int n = u.stats.yi_dong_li;
  u.stats.yi_dong_li = 0;
  u.xiu_lian += n;

  const int req = RequiredXiuLianForLevel(u.level);
  std::string msg = u.name + " 修炼 " + std::to_string(n) + " 次（修炼值 " + std::to_string(u.xiu_lian) + "/" + std::to_string(req) + "）";
  if (u.xiu_lian >= req) {
    msg += "，可渡劫";
  }
  return {true, msg};
}

TribulationSelectResult StartTribulation(GameState& state, const int unit_index) {
  if (state.game_over) {
    return {false, "对局已结束"};
  }
  if (unit_index < 0 || unit_index >= static_cast<int>(state.units.size())) {
    return {false, "无效单位"};
  }
  UnitState& u = state.units[unit_index];
  if (!u.IsAlive()) {
    return {false, "单位已倒地"};
  }
  if (u.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  if (u.pending_du_jie) {
    return {false, "已选择渡劫"};
  }
  const int req = RequiredXiuLianForLevel(u.level);
  if (u.xiu_lian < req) {
    return {false, "修炼值不足"};
  }
  if (u.stats.yi_dong_li != u.stats.yi_dong_li_max) {
    return {false, "需行动力满时才能渡劫"};
  }

  u.pending_du_jie = true;
  u.du_jie_wait_turns = 1;
  u.stats.yi_dong_li = 0;
  return {true, u.name + " 选择渡劫，将于下回合开始结算"};
}

void ResolveTribulationsForFaction(GameState& state, const int faction, std::string& out_message) {
  out_message.clear();

  for (auto& u : state.units) {
    if (!u.IsAlive()) {
      continue;
    }
    if (u.faction != faction) {
      continue;
    }
    if (!u.pending_du_jie) {
      continue;
    }

    if (u.du_jie_wait_turns > 0) {
      --u.du_jie_wait_turns;
    }
    if (u.du_jie_wait_turns > 0) {
      continue;
    }

    u.pending_du_jie = false;

    const int level = std::max(1, u.level);
    const int req = RequiredXiuLianForLevel(u.level);
    const int strikes = LightningCount(level);
    int total_dmg = 0;
    for (int i = 0; i < strikes; ++i) {
      const int dmg = LightningDamage(state, u, strikes, i);
      const int eff = std::max(0, dmg - u.stats.mo_kang);
      total_dmg += eff;
      u.stats.qi_xue = std::max(0, u.stats.qi_xue - eff);
      if (u.stats.qi_xue <= 0) {
        EnterDyingIfNeeded(u);
        break;
      }
    }

    std::string msg =
        u.name + " 渡劫，天雷 " + std::to_string(strikes) + " 道，雷法伤害合计 " + std::to_string(total_dmg);

    if (u.stats.qi_xue <= 0) {
      msg += "，渡劫失败，进入濒死";
      if (!out_message.empty()) {
        out_message += "；";
      }
      out_message += msg;
      continue;
    }

    const int before_level = u.level;
    const int before_tier = TitleTierForLevel(before_level);
    u.xiu_lian = std::max(0, u.xiu_lian - req);
    ++u.level;
    ApplySuccessGrowth(u);
    msg += "，渡劫成功，境界提升至 Lv" + std::to_string(u.level);
    const int after_tier = TitleTierForLevel(u.level);
    if (after_tier != before_tier) {
      ApplyTitleBreakthroughGrowth(u);
      msg += "，称号晋升为 " + std::string(u.TitleName());
    }
    if (!out_message.empty()) {
      out_message += "；";
    }
    out_message += msg;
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

}  // namespace xiuxian::core
