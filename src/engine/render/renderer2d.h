#pragma once

#include <string>
#include <vector>

#include "core/state/game_state.h"
#include "raylib.h"

namespace xiuxian::engine {

struct RenderConfig {
  int tile_size{64};
  int board_offset_x{20};
  int board_offset_y{20};
  int ui_offset_x{560};
  int ui_offset_y{20};
};

class Renderer2D {
 public:
  explicit Renderer2D(RenderConfig config);
  ~Renderer2D();

  void Render(const xiuxian::core::GameState& state, const std::vector<std::string>& log_lines);

 private:
  RenderConfig config_{};
  Font font_{};
  bool owns_font_{false};

  void DrawBoard(const xiuxian::core::GameState& state);
  void DrawUnits(const xiuxian::core::GameState& state);
  void DrawUi(const xiuxian::core::GameState& state, const std::vector<std::string>& log_lines);

  float MeasureTextWidth(const std::string& text, int font_size) const;
  void DrawTextUtf8(const std::string& text, int x, int y, int font_size, Color color) const;
};

}  // namespace xiuxian::engine

