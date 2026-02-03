#include <array>
#include <string>
#include <vector>

#include "raylib.h"

#include "core/derivation/attribute_derivation.h"
#include "core/derivation/fate_profile.h"
#include "core/derivation/siphash24.h"
#include "core/sim/action.h"
#include "core/state/game_state.h"
#include "core/systems/spell_system.h"
#include "core/systems/turn_system.h"
#include "engine/input/input_mapper.h"
#include "engine/render/renderer2d.h"

namespace {

std::string PickBirth(const std::string& name, const xiuxian::core::DerivationState& d) {
  const std::array<const char*, 12> births = {
      "甲子年 霜降", "乙丑年 寒露", "丙寅年 谷雨", "丁卯年 小满", "戊辰年 立秋", "己巳年 大雪",
      "庚午年 春分", "辛未年 处暑", "壬申年 冬至", "癸酉年 清明", "甲戌年 立冬", "乙亥年 惊蛰",
  };

  const std::uint64_t h = xiuxian::core::SipHash24(reinterpret_cast<const std::uint8_t*>(name.data()), name.size(), d.k0, d.k1);
  return births[static_cast<std::size_t>(h % births.size())];
}

xiuxian::core::GameState CreateMvpGame() {
  using xiuxian::core::DeriveBaseStats;
  using xiuxian::core::FateProfile;
  using xiuxian::core::GameState;
  using xiuxian::core::GridPos;
  using xiuxian::core::UnitId;
  using xiuxian::core::UnitState;

  GameState s{};
  s.board.width = 8;
  s.board.height = 8;

  s.derivation.k0 = 0x3a2f1e0d9c8b7a61ULL;
  s.derivation.k1 = 0x0f1e2d3c4b5a6978ULL;
  s.derivation.version = 1;

  UnitState u1{};
  u1.id = static_cast<UnitId>(1);
  u1.faction = 0;
  u1.name = "测试1";
  u1.pos = GridPos{1, 3};
  FateProfile p1;
  p1["name"] = u1.name;
  p1["birth"] = PickBirth(u1.name, s.derivation);
  p1["title"] = "云岚试剑";
  u1.stats = DeriveBaseStats(p1, s.derivation);
  AssignBaseSkill(u1);

  UnitState u2{};
  u2.id = static_cast<UnitId>(2);
  u2.faction = 1;
  u2.name = "测试2";
  u2.pos = GridPos{6, 3};
  FateProfile p2;
  p2["name"] = u2.name;
  p2["birth"] = PickBirth(u2.name, s.derivation);
  p2["title"] = "青冥听雨";
  u2.stats = DeriveBaseStats(p2, s.derivation);
  AssignBaseSkill(u2);

  s.units.push_back(u1);
  s.units.push_back(u2);
  s.turn.active_faction = 0;
  s.turn.active_unit_index = 0;
  s.turn.turn_number = 1;
  s.game_over = false;
  s.winner_unit_index = -1;
  s.RebuildOccupancy();

  return s;
}

void PushLog(std::vector<std::string>& lines, std::string msg) {
  if (msg.empty()) {
    return;
  }
  lines.push_back(std::move(msg));
  if (lines.size() > 50) {
    lines.erase(lines.begin(), lines.begin() + static_cast<std::ptrdiff_t>(lines.size() - 50));
  }
}

}  // namespace

int main() {
  const int screen_width = 920;
  const int screen_height = 700;
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(screen_width, screen_height, "XiuXian Tactics MVP");
  SetTargetFPS(60);

  xiuxian::core::GameState state = CreateMvpGame();
  std::vector<std::string> log_lines;
  PushLog(log_lines, "轮到 测试1");

  xiuxian::engine::InputMapper input;
  xiuxian::engine::Renderer2D renderer(xiuxian::engine::RenderConfig{});

  int windowed_w = screen_width;
  int windowed_h = screen_height;
  bool is_fullscreen = IsWindowFullscreen();

  while (!WindowShouldClose()) {
    if (!IsWindowFullscreen()) {
      windowed_w = GetScreenWidth();
      windowed_h = GetScreenHeight();
    }

    const bool alt_enter = (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && IsKeyPressed(KEY_ENTER);
    if (IsKeyPressed(KEY_F11) || alt_enter) {
      is_fullscreen = !IsWindowFullscreen();
      ToggleFullscreen();
      if (!is_fullscreen) {
        SetWindowSize(windowed_w, windowed_h);
      }
    }

    const xiuxian::core::Action action = input.Poll(state);
    if (action.type == xiuxian::core::ActionType::Reset) {
      state = CreateMvpGame();
      log_lines.clear();
      PushLog(log_lines, "已重置，轮到 测试1");
    } else {
      const xiuxian::core::ActionResult r = xiuxian::core::ApplyAction(state, action);
      if (r.applied || !r.message.empty()) {
        PushLog(log_lines, r.message);
      }
      if (state.game_over) {
        if (state.winner_unit_index >= 0 && state.winner_unit_index < static_cast<int>(state.units.size())) {
          PushLog(log_lines, state.units[state.winner_unit_index].name + " 获胜");
        } else {
          PushLog(log_lines, "对局结束");
        }
      }
    }

    renderer.Render(state, log_lines);
  }

  CloseWindow();
  return 0;
}

