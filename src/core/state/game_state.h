#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/derivation/attribute_derivation.h"
#include "core/state/board_state.h"
#include "core/state/unit_state.h"

namespace xiuxian::core {

struct TurnState {
  int active_faction{};
  int active_unit_index{};
  int turn_number{1};
  std::string last_event_message;
  bool learn_menu_open{};
  std::uint32_t learn_tag_filter{};
  int learn_element_filter{-1};
  int learn_selected_index{};
};

struct GameState {
  BoardState board{};
  std::vector<UnitState> units{};
  std::vector<int> occupancy{};
  TurnState turn{};
  DerivationState derivation{};

  bool game_over{};
  int winner_unit_index{-1};

  void RebuildOccupancy() {
    occupancy.assign(board.width * board.height, -1);
    for (int i = 0; i < static_cast<int>(units.size()); ++i) {
      if (!units[i].IsAlive()) {
        continue;
      }
      if (!board.InBounds(units[i].pos)) {
        continue;
      }
      occupancy[board.Index(units[i].pos)] = i;
    }
  }

  int UnitIndexAt(const GridPos& p) const {
    if (!board.InBounds(p)) {
      return -1;
    }
    if (occupancy.empty()) {
      return -1;
    }
    const int idx = occupancy[board.Index(p)];
    if (idx < 0 || idx >= static_cast<int>(units.size())) {
      return -1;
    }
    return idx;
  }

  UnitState* ActiveUnit() {
    if (turn.active_unit_index < 0 || turn.active_unit_index >= static_cast<int>(units.size())) {
      return nullptr;
    }
    return &units[turn.active_unit_index];
  }

  const UnitState* ActiveUnit() const {
    if (turn.active_unit_index < 0 || turn.active_unit_index >= static_cast<int>(units.size())) {
      return nullptr;
    }
    return &units[turn.active_unit_index];
  }
};

}  // namespace xiuxian::core

