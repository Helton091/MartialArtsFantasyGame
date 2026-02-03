#pragma once

#include <cstddef>
#include <cstdint>

namespace xiuxian::core {

std::uint64_t SipHash24(const std::uint8_t* data, std::size_t len, std::uint64_t k0, std::uint64_t k1);

}  // namespace xiuxian::core

