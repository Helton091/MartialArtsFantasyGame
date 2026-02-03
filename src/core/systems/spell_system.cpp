#include "core/systems/spell_system.h"

#include <algorithm>
#include <array>
#include <vector>

#include "core/derivation/siphash24.h"

namespace xiuxian::core {

enum class Element { Feng = 0, Huo = 1, Shui = 2, Tu = 3, Lei = 4 };
enum class Polarity { Guang = 0, An = 1 };

static constexpr int kBaseElements = 5;
static constexpr int kPolarities = 2;
static constexpr int kBaseSkillCount = kBaseElements * kPolarities;

static constexpr int kSkill_Guang_BaseHeal = 10;
static constexpr int kSkill_Guang_BaseShield = 11;
static constexpr int kSkill_An_BaseHeal = 12;
static constexpr int kSkill_An_BaseShield = 13;
static constexpr int kSkill_Guang_QiShield = 14;
static constexpr int kTotalSkillCount = 15;

static bool IsBaseSkillId(const int id) {
  return id >= 0 && id < kBaseSkillCount;
}

static bool IsHealSkillId(const int id) {
  return id == kSkill_Guang_BaseHeal || id == kSkill_An_BaseHeal;
}

static bool IsShieldSkillId(const int id) {
  return id == kSkill_Guang_BaseShield || id == kSkill_An_BaseShield;
}

static bool IsQiShieldSkillId(const int id) {
  return id == kSkill_Guang_QiShield;
}

static const char* ElementName(const Element e) {
  switch (e) {
    case Element::Feng:
      return "风";
    case Element::Huo:
      return "火";
    case Element::Shui:
      return "水";
    case Element::Tu:
      return "土";
    case Element::Lei:
      return "雷";
    default:
      return "未知";
  }
}

static const char* PolarityName(const Polarity p) {
  switch (p) {
    case Polarity::Guang:
      return "光";
    case Polarity::An:
      return "暗";
    default:
      return "未知";
  }
}

static int SkillId(const Polarity p, const Element e) {
  return static_cast<int>(p) * kBaseElements + static_cast<int>(e);
}

static bool DecodeSkillId(const int id, Polarity& out_p, Element& out_e) {
  if (!IsBaseSkillId(id)) {
    return false;
  }
  out_p = static_cast<Polarity>(id / kBaseElements);
  out_e = static_cast<Element>(id % kBaseElements);
  return true;
}

const char* BaseSkillName(const int base_skill_id) {
  static std::array<std::string, kBaseSkillCount> names;
  static bool inited = false;
  if (!inited) {
    for (int p = 0; p < kPolarities; ++p) {
      for (int e = 0; e < kBaseElements; ++e) {
        const auto pp = static_cast<Polarity>(p);
        const auto ee = static_cast<Element>(e);
        names[SkillId(pp, ee)] = std::string(PolarityName(pp)) + "·基础" + ElementName(ee) + "法术";
      }
    }
    inited = true;
  }
  if (base_skill_id < 0 || base_skill_id >= static_cast<int>(names.size())) {
    return "无技能";
  }
  return names[base_skill_id].c_str();
}

const char* SkillName(const int skill_id) {
  if (IsBaseSkillId(skill_id)) {
    return BaseSkillName(skill_id);
  }
  switch (skill_id) {
    case kSkill_Guang_BaseHeal:
      return "光·基础回复术";
    case kSkill_Guang_BaseShield:
      return "光·基础护盾术";
    case kSkill_An_BaseHeal:
      return "暗·基础回复术";
    case kSkill_An_BaseShield:
      return "暗·基础护盾术";
    case kSkill_Guang_QiShield:
      return "光·气盾术";
    default:
      return "无技能";
  }
}

int TotalSkillCount() {
  return kTotalSkillCount;
}

int SkillRequiredLevel(const int skill_id) {
  if (IsBaseSkillId(skill_id)) {
    return 1;
  }
  if (IsHealSkillId(skill_id) || IsShieldSkillId(skill_id)) {
    return 2;
  }
  if (IsQiShieldSkillId(skill_id)) {
    return 5;
  }
  return 999;
}

int SkillLearnCost(const int skill_id) {
  if (SkillRequiredLevel(skill_id) >= 999) {
    return 0;
  }
  return 20;
}

std::uint32_t SkillTags(const int skill_id) {
  if (IsBaseSkillId(skill_id)) {
    return SkillTag_Attack;
  }
  if (IsHealSkillId(skill_id)) {
    return SkillTag_Heal;
  }
  if (IsShieldSkillId(skill_id)) {
    return SkillTag_Defense;
  }
  if (IsQiShieldSkillId(skill_id)) {
    return SkillTag_Defense;
  }
  return 0;
}

const char* SkillTagName(const std::uint32_t single_tag) {
  switch (single_tag) {
    case SkillTag_Attack:
      return "攻击";
    case SkillTag_Heal:
      return "回复";
    case SkillTag_Defense:
      return "防御";
    default:
      return "未知";
  }
}

static bool DecodePolarityForSkillId(const int skill_id, Polarity& out_p) {
  if (IsBaseSkillId(skill_id)) {
    out_p = static_cast<Polarity>(skill_id / kBaseElements);
    return true;
  }
  if (skill_id == kSkill_Guang_BaseHeal || skill_id == kSkill_Guang_BaseShield) {
    out_p = Polarity::Guang;
    return true;
  }
  if (skill_id == kSkill_An_BaseHeal || skill_id == kSkill_An_BaseShield) {
    out_p = Polarity::An;
    return true;
  }
  if (skill_id == kSkill_Guang_QiShield) {
    out_p = Polarity::Guang;
    return true;
  }
  return false;
}

static bool CanLearnNewSkillAtLevel(const int level) {
  const int lv = std::max(1, level);
  if (lv == 2) {
    return true;
  }
  const int mod = lv % 5;
  return mod == 0 || mod == 1;
}

int MaxLearnedSkillSlots(const int level) {
  const int lv = std::max(1, level);
  return (lv / 5) * 2 + ((lv % 5) >= 1 ? 1 : 0) + (lv >= 2 ? 1 : 0);
}

const char* SkillPolarityName(const int skill_id) {
  Polarity p{};
  if (!DecodePolarityForSkillId(skill_id, p)) {
    return "未知";
  }
  return PolarityName(p);
}

const char* SkillElementName(const int skill_id) {
  if (!IsBaseSkillId(skill_id)) {
    return "无";
  }
  const int e = skill_id % kBaseElements;
  return ElementName(static_cast<Element>(e));
}

static int LingGenValueForElement(const UnitState& u, const Element e) {
  switch (e) {
    case Element::Feng:
      return u.stats.ling_gen.feng;
    case Element::Huo:
      return u.stats.ling_gen.huo;
    case Element::Shui:
      return u.stats.ling_gen.shui;
    case Element::Tu:
      return u.stats.ling_gen.tu;
    case Element::Lei:
      return u.stats.ling_gen.lei;
    default:
      return 0;
  }
}

static int LingGenValueForPolarity(const UnitState& u, const Polarity p) {
  switch (p) {
    case Polarity::Guang:
      return u.stats.ling_gen.guang;
    case Polarity::An:
      return u.stats.ling_gen.an;
    default:
      return 0;
  }
}

static void EnsureSkillList(UnitState& u) {
  if (!u.skill_ids.empty()) {
    if (u.active_skill_index < 0 || u.active_skill_index >= static_cast<int>(u.skill_ids.size())) {
      u.active_skill_index = 0;
    }
    if (u.active_skill_index >= 0 && u.active_skill_index < static_cast<int>(u.skill_ids.size())) {
      u.base_skill_id = u.skill_ids[u.active_skill_index];
    }
    return;
  }
  if (u.base_skill_id >= 0) {
    u.skill_ids.push_back(u.base_skill_id);
    u.active_skill_index = 0;
    return;
  }
  u.active_skill_index = 0;
}

void AssignBaseSkill(UnitState& u) {
  const int guang = u.stats.ling_gen.guang;
  const int an = u.stats.ling_gen.an;
  const Polarity p = (guang >= an) ? Polarity::Guang : Polarity::An;

  struct Cand {
    Element e;
    int v;
  };
  const std::array<Cand, kBaseElements> cands = {{
      {Element::Feng, u.stats.ling_gen.feng},
      {Element::Huo, u.stats.ling_gen.huo},
      {Element::Shui, u.stats.ling_gen.shui},
      {Element::Tu, u.stats.ling_gen.tu},
      {Element::Lei, u.stats.ling_gen.lei},
  }};

  Cand best = cands[0];
  for (const auto& c : cands) {
    if (c.v > best.v) {
      best = c;
    }
  }

  u.base_skill_id = SkillId(p, best.e);
  u.skill_ids.clear();
  u.skill_ids.push_back(u.base_skill_id);
  u.active_skill_index = 0;
}

static int ComputeSpellDamage(const UnitState& caster, const Element e) {
  const int lv = std::max(1, caster.level);
  const int lg = std::max(0, LingGenValueForElement(caster, e));
  const int dmg = 6 + 3 * lv + lg / 6;
  return std::max(1, dmg);
}

static int ComputeSpellCostZhenYuan(const UnitState& caster) {
  (void)caster;
  return 10;
}

static int QiShieldUpkeepCost(const UnitState& u) {
  const int tier = std::clamp(u.qi_shield_tier, 1, 3);
  const int lv = std::max(1, u.level);
  return tier * (2 + lv / 5);
}

static std::uint64_t RollU64(const GameState& state, const UnitState& c, const UnitState& t, const char* tag) {
  const std::string msg = std::string("spell|") + std::to_string(state.turn.turn_number) + "|" + std::to_string(c.id) + "|" +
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

CycleSkillResult CycleSkill(UnitState& u, const int delta) {
  if (u.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  EnsureSkillList(u);
  if (u.skill_ids.empty()) {
    return {false, "无技能"};
  }
  const int n = static_cast<int>(u.skill_ids.size());
  int idx = u.active_skill_index;
  if (n > 0) {
    idx = (idx + delta) % n;
    if (idx < 0) {
      idx += n;
    }
  }
  u.active_skill_index = idx;
  u.base_skill_id = u.skill_ids[u.active_skill_index];
  return {true, std::string("切换技能为 ") + SkillName(u.base_skill_id)};
}

std::vector<int> GetLearnableSkills(const UnitState& u, const std::uint32_t tag_filter, const int element_filter) {
  if (!CanLearnNewSkillAtLevel(u.level)) {
    return {};
  }
  std::vector<int> out;
  const int total = TotalSkillCount();
  for (int id = 0; id < total; ++id) {
    if (u.level < SkillRequiredLevel(id)) {
      continue;
    }
    if (std::find(u.skill_ids.begin(), u.skill_ids.end(), id) != u.skill_ids.end()) {
      continue;
    }
    if (tag_filter != 0) {
      if ((SkillTags(id) & tag_filter) == 0) {
        continue;
      }
    }
    if (element_filter != -1) {
      if (element_filter == 5) {
        if (IsBaseSkillId(id)) {
          continue;
        }
      } else {
        if (!IsBaseSkillId(id)) {
          continue;
        }
        if ((id % kBaseElements) != element_filter) {
          continue;
        }
      }
    }
    out.push_back(id);
  }
  return out;
}

LearnSkillResult LearnSkill(GameState& state, const int unit_index, const int skill_id) {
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
  if (u.stats.yi_dong_li <= 0) {
    return {false, "行动力不足"};
  }

  if (!CanLearnNewSkillAtLevel(u.level)) {
    return {false, "当前等级无法领悟新技能"};
  }

  EnsureSkillList(u);
  const int cap = MaxLearnedSkillSlots(u.level);
  if (static_cast<int>(u.skill_ids.size()) >= cap) {
    return {false, "技能已满"};
  }

  if (skill_id < 0 || skill_id >= TotalSkillCount()) {
    return {false, "无可学习技能"};
  }
  if (u.level < SkillRequiredLevel(skill_id)) {
    return {false, "无可学习技能"};
  }
  if (std::find(u.skill_ids.begin(), u.skill_ids.end(), skill_id) != u.skill_ids.end()) {
    return {false, "无可学习技能"};
  }

  const int cost = SkillLearnCost(skill_id);
  if (u.xiu_lian < cost) {
    return {false, "修炼值不足"};
  }

  u.stats.yi_dong_li -= 1;
  u.xiu_lian -= cost;
  u.skill_ids.push_back(skill_id);
  u.active_skill_index = static_cast<int>(u.skill_ids.size()) - 1;
  u.base_skill_id = skill_id;

  return {true, std::string("学习 ") + SkillName(skill_id) + "（消耗修炼值 " + std::to_string(cost) + "）"};
}

SpellCastResult CastBaseSpell(GameState& state, const int caster_index) {
  if (state.game_over) {
    return {false, "对局已结束"};
  }
  if (caster_index < 0 || caster_index >= static_cast<int>(state.units.size())) {
    return {false, "无效单位"};
  }
  UnitState& c = state.units[caster_index];
  if (!c.IsAlive()) {
    return {false, "单位已倒地"};
  }
  if (c.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  if (c.stats.yi_dong_li <= 0) {
    return {false, "行动力不足"};
  }

  EnsureSkillList(c);
  if (c.base_skill_id < 0) {
    return {false, "无技能"};
  }

  const int sid = c.base_skill_id;

  if (IsQiShieldSkillId(sid)) {
    c.stats.yi_dong_li -= 1;
    if (c.qi_shield_active) {
      c.qi_shield_active = false;
      c.qi_shield_tier = 0;
      state.RebuildOccupancy();
      return {true, c.name + " 关闭 光·气盾术"};
    }
    c.qi_shield_active = true;
    c.qi_shield_tier = 1;
    state.RebuildOccupancy();
    return {true, c.name + " 开启 光·气盾术（档位1，每回合耗蓝 " + std::to_string(QiShieldUpkeepCost(c)) + "）"};
  }

  const int cost_zy = ComputeSpellCostZhenYuan(c);
  if (c.stats.zhen_yuan < cost_zy) {
    return {false, "真元不足"};
  }

  if (IsHealSkillId(sid)) {
    c.stats.yi_dong_li -= 1;
    c.stats.zhen_yuan -= cost_zy;

    Polarity sp{};
    if (!DecodePolarityForSkillId(sid, sp)) {
      return {false, "无效技能"};
    }
    const int lv = std::max(1, c.level);
    const int lg = std::max(0, LingGenValueForPolarity(c, sp));
    const int heal = std::max(1, 10 + 4 * lv + lg / 6);
    const int healed = ApplyHeal(c, heal);
    state.RebuildOccupancy();

    return {true, c.name + " 施放 " + SkillName(sid) + "，回复 " + std::to_string(healed) + " 点气血"};
  }

  if (IsShieldSkillId(sid)) {
    c.stats.yi_dong_li -= 1;
    c.stats.zhen_yuan -= cost_zy;

    Polarity sp{};
    if (!DecodePolarityForSkillId(sid, sp)) {
      return {false, "无效技能"};
    }
    const int lv = std::max(1, c.level);
    const int lg = std::max(0, LingGenValueForPolarity(c, sp));
    const int shield = std::max(1, 12 + 5 * lv + lg / 6);
    c.shield += shield;
    c.shield_turns = std::max(c.shield_turns, 2);
    state.RebuildOccupancy();

    return {true, c.name + " 施放 " + SkillName(sid) + "，获得 " + std::to_string(shield) + " 点护盾"};
  }

  Polarity p{};
  Element e{};
  if (!DecodeSkillId(sid, p, e)) {
    return {false, "无效技能"};
  }

  const GridPos dirs[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  for (const auto& d : dirs) {
    const GridPos p0{c.pos.x + d.x, c.pos.y + d.y};
    const int target_index = state.UnitIndexAt(p0);
    if (target_index == -1 || target_index == caster_index) {
      continue;
    }
    UnitState& t = state.units[target_index];
    if (!t.IsAlive()) {
      continue;
    }
    if (t.faction == c.faction) {
      continue;
    }

    c.stats.yi_dong_li -= 1;
    c.stats.zhen_yuan -= cost_zy;

    bool delayed = false;
    if (t.pending_du_jie) {
      t.du_jie_wait_turns = std::max(1, t.du_jie_wait_turns + 1);
      delayed = true;
    }

    const int dodge_roll = static_cast<int>(RollU64(state, c, t, "dodge") % 100ULL);
    const int eff_dodge = ApplyLevelDiffBonus(t.stats.shan_bi, t.level, c.level);
    if (dodge_roll < eff_dodge) {
      state.RebuildOccupancy();
      std::string msg = c.name + " 施放 " + SkillName(sid) + " 攻击 " + t.name + "，被闪避";
      if (delayed) {
        msg += "，渡劫受扰，顺延一回合";
      }
      return {true, msg};
    }

    const int raw = ComputeSpellDamage(c, e);
    int dmg = std::max(1, raw - std::max(0, t.stats.mo_kang));
    const int crit_roll = static_cast<int>(RollU64(state, c, t, "crit") % 100ULL);
    const int eff_crit = ApplyLevelDiffBonus(c.stats.bao_ji, c.level, t.level);
    const bool crit = crit_roll < eff_crit;
    if (crit) {
      dmg *= 2;
    }

    const int hp_dmg = ApplyDamage(t, dmg);
    const bool dying_now = (t.stats.qi_xue <= 0) ? EnterDyingIfNeeded(t) : false;
    state.RebuildOccupancy();

    std::string msg = c.name + " 施放 " + SkillName(sid) + (crit ? "（暴击）" : "") + "，对 " + t.name + " 造成 " +
                      std::to_string(hp_dmg) + " 点" + ElementName(e) + "法术伤害";
    if (delayed) {
      msg += "，渡劫受扰，顺延一回合";
    }

    if (dying_now) {
      msg += "，" + t.name + " 进入濒死";
    }

    return {true, msg};
  }

  return {false, "四邻无可施法目标"};
}

}  // namespace xiuxian::core
