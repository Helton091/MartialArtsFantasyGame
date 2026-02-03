#include "core/systems/movement_system.h"

namespace xiuxian::core {

MoveResult TryMove(GameState& state, const int unit_index, const int dx, const int dy) {
  if (state.game_over) {
    return {false, "对局已结束"};
  }
  if (unit_index < 0 || unit_index >= static_cast<int>(state.units.size())) {
    return {false, "无效单位"};
  }
  if (dx == 0 && dy == 0) {
    return {false, "未移动"};
  }
  if ((dx != 0 && dy != 0) || (dx < -1 || dx > 1) || (dy < -1 || dy > 1)) {
    return {false, "只能上下左右移动1格"};
  }

  UnitState& u = state.units[unit_index];
  if (!u.IsAlive()) {
    return {false, "单位已倒地"};
  }
  if (u.IsDying()) {
    return {false, "濒死，无法行动"};
  }
  if (u.stats.yi_dong_li <= 0) {
    return {false, "移动力不足"};
  }

  const GridPos to{u.pos.x + dx, u.pos.y + dy};
  if (!state.board.InBounds(to)) {
    return {false, "越界"};
  }
  const int occ = state.UnitIndexAt(to);
  if (occ != -1) {
    return {false, "目标格被占用"};
  }

  const GridPos from = u.pos;
  u.pos = to;
  u.stats.yi_dong_li -= 1;
  state.RebuildOccupancy();
  return {true, u.name + " 移动 " + "(" + std::to_string(from.x) + "," + std::to_string(from.y) + ")" + " -> " +
                    "(" + std::to_string(to.x) + "," + std::to_string(to.y) + ")"};
}

}  // namespace xiuxian::core

