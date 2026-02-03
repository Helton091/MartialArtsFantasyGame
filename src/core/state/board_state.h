#pragma once

#include <cstdint>

namespace xiuxian::core {

struct GridPos {
  int x{};
  int y{};
};

inline bool operator==(const GridPos& a, const GridPos& b) {
  return a.x == b.x && a.y == b.y;
}

struct BoardState {
  int width{8};
  int height{8};

  bool InBounds(const GridPos& p) const {
    return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
  }

  int Index(const GridPos& p) const {
    return p.y * width + p.x;
  }
};

}  // namespace xiuxian::core

