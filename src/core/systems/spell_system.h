#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/state/game_state.h"

namespace xiuxian::core {

enum SkillTag : std::uint32_t {
  SkillTag_Attack = 1u << 0,
  SkillTag_Heal = 1u << 1,
  SkillTag_Defense = 1u << 2,
};

struct SpellCastResult {
  bool casted{};
  std::string message;
};

struct LearnSkillResult {
  bool learned{};
  std::string message;
};

struct CycleSkillResult {
  bool cycled{};
  std::string message;
};

const char* BaseSkillName(int base_skill_id);
const char* SkillName(int skill_id);
int TotalSkillCount();
int SkillRequiredLevel(int skill_id);
int SkillLearnCost(int skill_id);
std::uint32_t SkillTags(int skill_id);
const char* SkillTagName(std::uint32_t single_tag);
const char* SkillPolarityName(int skill_id);
const char* SkillElementName(int skill_id);
std::vector<int> GetLearnableSkills(const UnitState& u, std::uint32_t tag_filter, int element_filter);
int MaxLearnedSkillSlots(int level);
void AssignBaseSkill(UnitState& u);
SpellCastResult CastBaseSpell(GameState& state, int caster_index);
LearnSkillResult LearnSkill(GameState& state, int unit_index, int skill_id);
CycleSkillResult CycleSkill(UnitState& u, int delta);

}  // namespace xiuxian::core
