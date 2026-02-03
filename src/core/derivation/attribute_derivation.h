#pragma once

#include <cstdint>

#include "core/derivation/fate_profile.h"
#include "core/state/unit_state.h"

namespace xiuxian::core {

struct DerivationState {
  std::uint64_t k0{};
  std::uint64_t k1{};
  std::uint32_t version{1};
};

UnitStats DeriveBaseStats(const FateProfile& profile, const DerivationState& state);

}  // namespace xiuxian::core

