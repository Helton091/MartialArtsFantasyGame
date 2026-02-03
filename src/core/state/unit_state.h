#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "core/state/board_state.h"

namespace xiuxian::core {

using UnitId = std::int32_t;

struct LingGen {
  int feng{};
  int huo{};
  int shui{};
  int tu{};
  int lei{};
  int guang{};
  int an{};
};

struct UnitStats {
  int qi_xue{};
  int qi_xue_max{};
  int gong{};
  int fang{};
  int mo_kang{};
  int shan_bi{};
  int bao_ji{};
  int zhen_yuan{};
  int zhen_yuan_max{};
  int yi_dong_li{};
  int yi_dong_li_max{};
  LingGen ling_gen{};
};

inline int TitleTierForLevel(const int level) {
  const int lv = std::max(1, level);
  if (lv <= 5) {
    return 0;
  }
  if (lv <= 10) {
    return 1;
  }
  if (lv <= 15) {
    return 2;
  }
  if (lv <= 20) {
    return 3;
  }
  if (lv <= 25) {
    return 4;
  }
  return 5;
}

inline const char* TitleNameForLevel(const int level) {
  switch (TitleTierForLevel(level)) {
    case 0:
      return "地仙";
    case 1:
      return "天仙";
    case 2:
      return "真仙";
    case 3:
      return "太乙真仙";
    case 4:
      return "太乙金仙";
    default:
      return "大罗金仙";
  }
}

struct UnitState {
  UnitId id{};
  int faction{};
  std::string name;
  GridPos pos{};
  UnitStats stats{};
  int level{1};
  int xiu_lian{};
  bool pending_du_jie{};
  int du_jie_wait_turns{};
  int base_skill_id{-1};
  std::vector<int> skill_ids;
  int active_skill_index{};
  int shield{};
  int shield_turns{};
  bool qi_shield_active{};
  int qi_shield_tier{};
  bool dead{};
  int dying_turns{};

  bool IsAlive() const {
    return !dead;
  }

  bool IsDying() const {
    return dying_turns > 0;
  }

  bool CanAct() const {
    return IsAlive() && !IsDying();
  }

  const char* TitleName() const {
    return TitleNameForLevel(level);
  }
};

inline int QiShieldDamageReduction(const UnitState& u) {
  if (!u.qi_shield_active) {
    return 0;
  }
  const int tier = std::clamp(u.qi_shield_tier, 1, 3);
  const int lv = std::max(1, u.level);
  const int base = 1 + lv / 5;
  const int lg = std::max(0, u.stats.ling_gen.guang);
  const int bonus = lg / 50;
  return tier * base + bonus;
}

inline int ApplyDamage(UnitState& u, const int amount) {
  int remain = std::max(0, amount);
  if (remain <= 0) {
    return 0;
  }
  if (u.qi_shield_active) {
    const int red = QiShieldDamageReduction(u);
    remain = std::max(1, remain - red);
  }
  if (u.shield > 0) {
    const int used = std::min(u.shield, remain);
    u.shield -= used;
    remain -= used;
  }
  u.stats.qi_xue -= remain;
  return remain;
}

inline int ApplyHeal(UnitState& u, const int amount) {
  const int heal = std::max(0, amount);
  if (heal <= 0) {
    return 0;
  }
  const int before = u.stats.qi_xue;
  u.stats.qi_xue = std::min(u.stats.qi_xue_max, u.stats.qi_xue + heal);
  if (u.stats.qi_xue > 0) {
    u.dying_turns = 0;
  }
  return u.stats.qi_xue - before;
}

}  // namespace xiuxian::core
