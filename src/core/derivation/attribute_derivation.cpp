#include "core/derivation/attribute_derivation.h"

#include <string>

#include "core/derivation/siphash24.h"

namespace xiuxian::core {

static std::string Canonicalize(const FateProfile& profile, const std::uint32_t version) {
  std::string s;
  s.reserve(256);
  s.append("v=");
  s.append(std::to_string(version));
  s.push_back('\n');
  for (const auto& [k, v] : profile) {
    s.append(k);
    s.push_back('=');
    s.append(v);
    s.push_back('\n');
  }
  return s;
}

static int MapToRange(const std::uint64_t v, const int min_inclusive, const int max_inclusive) {
  const std::uint64_t span = static_cast<std::uint64_t>(max_inclusive - min_inclusive + 1);
  return min_inclusive + static_cast<int>(v % span);
}

static std::uint64_t DeriveU64(const std::string& canonical, const char* tag, const DerivationState& state) {
  std::string msg;
  msg.reserve(canonical.size() + 32);
  msg.append(canonical);
  msg.append(tag);
  return SipHash24(reinterpret_cast<const std::uint8_t*>(msg.data()), msg.size(), state.k0, state.k1);
}

UnitStats DeriveBaseStats(const FateProfile& profile, const DerivationState& state) {
  const std::string canonical = Canonicalize(profile, state.version);

  UnitStats stats{};
  stats.qi_xue_max = MapToRange(DeriveU64(canonical, "|qi_xue_max", state), 80, 140);
  stats.qi_xue = stats.qi_xue_max;

  stats.gong = MapToRange(DeriveU64(canonical, "|gong", state), 12, 28);
  stats.fang = MapToRange(DeriveU64(canonical, "|fang", state), 3, 12);
  stats.mo_kang = MapToRange(DeriveU64(canonical, "|mo_kang", state), 0, 20);
  stats.shan_bi = MapToRange(DeriveU64(canonical, "|shan_bi", state), 0, 25);
  stats.bao_ji = MapToRange(DeriveU64(canonical, "|bao_ji", state), 0, 25);

  stats.zhen_yuan_max = MapToRange(DeriveU64(canonical, "|zhen_yuan_max", state), 30, 90);
  stats.zhen_yuan = stats.zhen_yuan_max;

  stats.yi_dong_li_max = MapToRange(DeriveU64(canonical, "|yi_dong_li_max", state), 3, 6);
  stats.yi_dong_li = stats.yi_dong_li_max;

  stats.ling_gen.feng = MapToRange(DeriveU64(canonical, "|ling_gen_feng", state), 0, 100);
  stats.ling_gen.huo = MapToRange(DeriveU64(canonical, "|ling_gen_huo", state), 0, 100);
  stats.ling_gen.shui = MapToRange(DeriveU64(canonical, "|ling_gen_shui", state), 0, 100);
  stats.ling_gen.tu = MapToRange(DeriveU64(canonical, "|ling_gen_tu", state), 0, 100);
  stats.ling_gen.lei = MapToRange(DeriveU64(canonical, "|ling_gen_lei", state), 0, 100);
  stats.ling_gen.guang = MapToRange(DeriveU64(canonical, "|ling_gen_guang", state), 0, 100);
  stats.ling_gen.an = MapToRange(DeriveU64(canonical, "|ling_gen_an", state), 0, 100);

  return stats;
}

}  // namespace xiuxian::core

