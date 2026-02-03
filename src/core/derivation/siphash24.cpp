#include "core/derivation/siphash24.h"

namespace xiuxian::core {

static inline std::uint64_t Rotl(const std::uint64_t x, const int b) {
  return (x << b) | (x >> (64 - b));
}

static inline std::uint64_t ReadU64LE(const std::uint8_t* p) {
  return (static_cast<std::uint64_t>(p[0]) << 0) | (static_cast<std::uint64_t>(p[1]) << 8) |
         (static_cast<std::uint64_t>(p[2]) << 16) | (static_cast<std::uint64_t>(p[3]) << 24) |
         (static_cast<std::uint64_t>(p[4]) << 32) | (static_cast<std::uint64_t>(p[5]) << 40) |
         (static_cast<std::uint64_t>(p[6]) << 48) | (static_cast<std::uint64_t>(p[7]) << 56);
}

static inline void SipRound(std::uint64_t& v0, std::uint64_t& v1, std::uint64_t& v2, std::uint64_t& v3) {
  v0 += v1;
  v1 = Rotl(v1, 13);
  v1 ^= v0;
  v0 = Rotl(v0, 32);

  v2 += v3;
  v3 = Rotl(v3, 16);
  v3 ^= v2;

  v0 += v3;
  v3 = Rotl(v3, 21);
  v3 ^= v0;

  v2 += v1;
  v1 = Rotl(v1, 17);
  v1 ^= v2;
  v2 = Rotl(v2, 32);
}

std::uint64_t SipHash24(const std::uint8_t* data, const std::size_t len, const std::uint64_t k0,
                        const std::uint64_t k1) {
  std::uint64_t v0 = 0x736f6d6570736575ULL ^ k0;
  std::uint64_t v1 = 0x646f72616e646f6dULL ^ k1;
  std::uint64_t v2 = 0x6c7967656e657261ULL ^ k0;
  std::uint64_t v3 = 0x7465646279746573ULL ^ k1;

  const std::uint8_t* end = data + (len & ~static_cast<std::size_t>(7));
  const std::uint8_t* p = data;

  while (p != end) {
    const std::uint64_t m = ReadU64LE(p);
    p += 8;
    v3 ^= m;
    SipRound(v0, v1, v2, v3);
    SipRound(v0, v1, v2, v3);
    v0 ^= m;
  }

  std::uint64_t b = static_cast<std::uint64_t>(len) << 56;
  const std::size_t left = len & 7;
  for (std::size_t i = 0; i < left; ++i) {
    b |= static_cast<std::uint64_t>(p[i]) << (8 * i);
  }

  v3 ^= b;
  SipRound(v0, v1, v2, v3);
  SipRound(v0, v1, v2, v3);
  v0 ^= b;

  v2 ^= 0xff;
  SipRound(v0, v1, v2, v3);
  SipRound(v0, v1, v2, v3);
  SipRound(v0, v1, v2, v3);
  SipRound(v0, v1, v2, v3);

  return v0 ^ v1 ^ v2 ^ v3;
}

}  // namespace xiuxian::core

