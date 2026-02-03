#include "engine/render/renderer2d.h"

#include <algorithm>
#include <set>
#include <vector>

#include "core/systems/cultivation_system.h"
#include "core/systems/spell_system.h"
#include "raylib.h"

namespace xiuxian::engine {

static int CellToScreenX(const RenderConfig& c, const int x) {
  return c.board_offset_x + x * c.tile_size;
}

static int CellToScreenY(const RenderConfig& c, const int y) {
  return c.board_offset_y + y * c.tile_size;
}

static std::vector<int> BuildCodepoints(const std::vector<std::string>& samples) {
  std::set<int> cps;
  for (int cp = 32; cp <= 126; ++cp) {
    cps.insert(cp);
  }
  for (const auto& s : samples) {
    const char* p = s.c_str();
    while (*p != '\0') {
      int bytes = 0;
      const int cp = GetCodepointNext(p, &bytes);
      if (bytes <= 0) {
        break;
      }
      cps.insert(cp);
      p += bytes;
    }
  }
  return {cps.begin(), cps.end()};
}

Renderer2D::Renderer2D(RenderConfig config) : config_(config) {
  const std::vector<std::string> samples = {
      "修仙战棋 MVP",
      "（",
      "）",
      "，",
      "；",
      "·",
      "气血: ",
      "攻: ",
      "防: ",
      "魔抗: ",
      "闪避: ",
      "暴击: ",
      "%",
      "真元: ",
      "移动力: ",
      "技能: ",
      "等级: ",
      "修炼值: ",
      "可渡劫",
      "等待渡劫",
      "待满行动力",
      "灵根: ",
      "风",
      "火",
      "水",
      "土",
      "雷",
      "光",
      "暗",
      "全屏",
      "方向键:移动  Space:攻击  X:法术  Z:切换技能  L:学习技能",
      "C:修炼  T:渡劫  Enter:结束回合  F11:全屏  R:重置",
      "1/2/3:气盾档位",
      "事件:",
      "对局结束",
      "获胜",
      "轮到 ",
      "已重置，轮到 ",
      "本方移动力耗尽",
      "未知单位",
      "移动",
      "攻击",
      "被闪避",
      "（暴击）",
      "施放",
      "法术伤害",
      "修炼",
      "渡劫",
      "选择渡劫，将于下回合开始结算",
      "渡劫受扰，顺延一回合",
      "天雷落下",
      "雷法伤害",
      "次",
      "道",
      "合计",
      "身死道消",
      "境界提升至",
      "修炼 0 次（修炼值 0/0），可渡劫",
      "渡劫，天雷 0 道，雷法伤害合计 0",
      "渡劫失败，身死道消",
      "渡劫成功，境界提升至 Lv0",
      "渡劫成功",
      "渡劫失败",
      "造成 ",
      "点伤害",
      "倒地",
      "四邻无可攻击目标",
      "四邻无可施法目标",
      "行动方已倒地，跳过回合",
      "无效单位",
      "单位已倒地",
      "行动力不足",
      "真元不足",
      "技能已满",
      "无可学习技能",
      "学习",
      "消耗修炼值",
      "切换技能为",
      "称号: ",
      "称号晋升为 ",
      "地仙",
      "天仙",
      "真仙",
      "太乙真仙",
      "太乙金仙",
      "大罗金仙",
      "濒死",
      "进入濒死",
      "濒死，无法行动",
      "移动力不足",
      "未移动",
      "只能上下左右移动1格",
      "越界",
      "目标格被占用",
      "正在等待渡劫",
      "已选择渡劫",
      "修炼值不足",
      "需行动力满时才能渡劫",
      "光·基础风法术",
      "光·基础火法术",
      "光·基础水法术",
      "光·基础土法术",
      "光·基础雷法术",
      "暗·基础风法术",
      "暗·基础火法术",
      "暗·基础水法术",
      "暗·基础土法术",
      "暗·基础雷法术",
      "光·基础回复术",
      "光·基础护盾术",
      "暗·基础回复术",
      "暗·基础护盾术",
      "光·气盾术",
      "护盾: ",
      "气盾: ",
      "档",
      "减伤",
      "学习技能菜单",
      "筛选",
      "标签",
      "元素",
      "全部",
      "无",
      "选择",
      "确认",
      "取消",
      "测试1",
      "测试2",
  };
  std::vector<int> codepoints = BuildCodepoints(samples);

  const char* candidates[] = {
      "C:/Windows/Fonts/msyh.ttc",
      "C:/Windows/Fonts/msyh.ttf",
      "C:/Windows/Fonts/simhei.ttf",
      "C:/Windows/Fonts/simsun.ttc",
      "C:/Windows/Fonts/simkai.ttf",
  };

  for (const char* path : candidates) {
    if (!FileExists(path)) {
      continue;
    }
    Font f = LoadFontEx(path, 28, codepoints.data(), static_cast<int>(codepoints.size()));
    if (f.texture.id != 0) {
      font_ = f;
      owns_font_ = true;
      break;
    }
    UnloadFont(f);
  }

  if (!owns_font_) {
    font_ = GetFontDefault();
  }
}

Renderer2D::~Renderer2D() {
  if (owns_font_) {
    UnloadFont(font_);
  }
}

void Renderer2D::Render(const xiuxian::core::GameState& state, const std::vector<std::string>& log_lines) {
  BeginDrawing();
  ClearBackground(Color{20, 18, 24, 255});

  DrawBoard(state);
  DrawUnits(state);
  DrawUi(state, log_lines);

  EndDrawing();
}

void Renderer2D::DrawBoard(const xiuxian::core::GameState& state) {
  const int w = state.board.width;
  const int h = state.board.height;

  const Color line = Color{70, 70, 90, 255};
  const Color fill = Color{30, 30, 44, 255};

  const int board_px_w = w * config_.tile_size;
  const int board_px_h = h * config_.tile_size;
  DrawRectangle(config_.board_offset_x, config_.board_offset_y, board_px_w, board_px_h, fill);

  for (int y = 0; y <= h; ++y) {
    DrawLine(config_.board_offset_x, config_.board_offset_y + y * config_.tile_size, config_.board_offset_x + board_px_w,
             config_.board_offset_y + y * config_.tile_size, line);
  }
  for (int x = 0; x <= w; ++x) {
    DrawLine(config_.board_offset_x + x * config_.tile_size, config_.board_offset_y, config_.board_offset_x + x * config_.tile_size,
             config_.board_offset_y + board_px_h, line);
  }
}

void Renderer2D::DrawUnits(const xiuxian::core::GameState& state) {
  for (int i = 0; i < static_cast<int>(state.units.size()); ++i) {
    const auto& u = state.units[i];
    if (!u.IsAlive()) {
      continue;
    }

    const int x = CellToScreenX(config_, u.pos.x);
    const int y = CellToScreenY(config_, u.pos.y);
    const int pad = 8;
    Rectangle r{static_cast<float>(x + pad), static_cast<float>(y + pad),
                static_cast<float>(config_.tile_size - pad * 2), static_cast<float>(config_.tile_size - pad * 2)};

    const Color body = (i == 0) ? Color{180, 120, 80, 255} : Color{80, 140, 200, 255};
    DrawRectangleRec(r, body);

    if (i == state.turn.active_unit_index && !state.game_over) {
      DrawRectangleLinesEx(r, 3.0f, Color{230, 210, 120, 255});
    }

    const int font_size = 18;
    const int text_w = static_cast<int>(MeasureTextWidth(u.name, font_size));
    DrawTextUtf8(u.name, x + (config_.tile_size - text_w) / 2, y + config_.tile_size / 2 - font_size / 2, font_size,
                 Color{240, 240, 240, 255});
  }
}

static void DrawUnitPanel(const int x, const int y, const xiuxian::core::UnitState& u, const bool active, const Font& font) {
  const int w = 300;
  const int h = 282;
  const Color bg = active ? Color{40, 46, 58, 255} : Color{34, 34, 44, 255};
  const Color border = active ? Color{230, 210, 120, 255} : Color{80, 80, 100, 255};

  DrawRectangle(x, y, w, h, bg);
  DrawRectangleLines(x, y, w, h, border);

  const std::string name_line =
      u.name + "（" + std::string(u.TitleName()) + "）" + (u.IsDying() ? std::string(" 濒死") : std::string());
  DrawTextEx(font, name_line.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 10)}, 22.0f, 1.0f,
             Color{240, 240, 240, 255});

  const int req = xiuxian::core::RequiredXiuLianForLevel(u.level);
  const bool can_trib = (u.xiu_lian >= req) && (u.stats.yi_dong_li == u.stats.yi_dong_li_max) && !u.pending_du_jie;
  const std::string line0 =
      "等级: Lv" + std::to_string(u.level) + "  修炼值: " + std::to_string(u.xiu_lian) + "/" + std::to_string(req) +
      (u.pending_du_jie ? "  等待渡劫" : (u.xiu_lian >= req ? (can_trib ? "  可渡劫" : "  待满行动力") : ""));
  const int skill_n = static_cast<int>(u.skill_ids.size());
  const int skill_i = (skill_n > 0) ? std::clamp(u.active_skill_index, 0, skill_n - 1) : 0;
  const std::string line1 = std::string("技能: ") + xiuxian::core::SkillName(u.base_skill_id) +
                            (skill_n > 0 ? (" (" + std::to_string(skill_i + 1) + "/" + std::to_string(skill_n) + ")") : "");
  std::string line2 = "气血: " + std::to_string(u.stats.qi_xue) + "/" + std::to_string(u.stats.qi_xue_max);
  if (u.shield > 0) {
    line2 += "  护盾: " + std::to_string(u.shield);
  }
  if (u.qi_shield_active) {
    const int tier = std::clamp(u.qi_shield_tier, 1, 3);
    const int red = xiuxian::core::QiShieldDamageReduction(u);
    line2 += "  气盾: 档" + std::to_string(tier) + " 减伤" + std::to_string(red);
  }
  const std::string line3 = "攻: " + std::to_string(u.stats.gong) + "  防: " + std::to_string(u.stats.fang);
  const std::string line4 = "魔抗: " + std::to_string(u.stats.mo_kang) + "  闪避: " + std::to_string(u.stats.shan_bi) +
                            "%  暴击: " + std::to_string(u.stats.bao_ji) + "%";
  const std::string line5 = "真元: " + std::to_string(u.stats.zhen_yuan) + "/" + std::to_string(u.stats.zhen_yuan_max);
  const std::string line6 =
      "移动力: " + std::to_string(u.stats.yi_dong_li) + "/" + std::to_string(u.stats.yi_dong_li_max);
  const std::string line7 = "灵根: 风" + std::to_string(u.stats.ling_gen.feng) + " 火" + std::to_string(u.stats.ling_gen.huo) +
                            " 水" + std::to_string(u.stats.ling_gen.shui) + " 土" + std::to_string(u.stats.ling_gen.tu);
  const std::string line8 = "      雷" + std::to_string(u.stats.ling_gen.lei) + " 光" + std::to_string(u.stats.ling_gen.guang) +
                            " 暗" + std::to_string(u.stats.ling_gen.an);

  DrawTextEx(font, line0.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 44)}, 18.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line1.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 66)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line2.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 92)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line3.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 118)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line4.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 144)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line5.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 170)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line6.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 196)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line7.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 222)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
  DrawTextEx(font, line8.c_str(), Vector2{static_cast<float>(x + 10), static_cast<float>(y + 248)}, 20.0f, 1.0f,
             Color{220, 220, 230, 255});
}

void Renderer2D::DrawUi(const xiuxian::core::GameState& state, const std::vector<std::string>& log_lines) {
  const int x = config_.ui_offset_x;
  const int y = config_.ui_offset_y;

  DrawTextUtf8("修仙战棋 MVP", x, y, 26, Color{230, 230, 240, 255});

  if (state.units.size() >= 1) {
    DrawUnitPanel(x, y + 40, state.units[0], state.turn.active_unit_index == 0 && !state.game_over, font_);
  }
  if (state.units.size() >= 2) {
    DrawUnitPanel(x, y + 352, state.units[1], state.turn.active_unit_index == 1 && !state.game_over, font_);
  }

  const int board_px_w = state.board.width * config_.tile_size;
  const int board_px_h = state.board.height * config_.tile_size;
  const int below_board_y = config_.board_offset_y + board_px_h;
  const int clip_h = std::max(0, GetScreenHeight() - below_board_y);

  BeginScissorMode(config_.board_offset_x, below_board_y, board_px_w, clip_h);

  const int tip_y = below_board_y + 14;
  const std::string tip1 = "方向键:移动  Space:攻击  X:法术  Z:切换技能  L:学习技能  1/2/3:气盾档位";
  const std::string tip2 = "C:修炼  T:渡劫  Enter:结束回合  F11:全屏  R:重置";
  DrawTextUtf8(tip1, config_.board_offset_x, tip_y, 20, Color{210, 210, 220, 255});
  DrawTextUtf8(tip2, config_.board_offset_x, tip_y + 22, 20, Color{210, 210, 220, 255});

  const int log_x = config_.board_offset_x;
  const int log_y = below_board_y + 74;
  DrawTextUtf8("事件:", log_x, log_y, 20, Color{200, 200, 210, 255});

  const int max_lines = 6;
  const int start = std::max(0, static_cast<int>(log_lines.size()) - max_lines);
  int row = 0;
  for (int i = start; i < static_cast<int>(log_lines.size()); ++i) {
    DrawTextUtf8(log_lines[i], log_x + 60, log_y + row * 22, 18, Color{190, 190, 205, 255});
    ++row;
  }

  EndScissorMode();

  if (!state.game_over && state.turn.learn_menu_open) {
    const xiuxian::core::UnitState* au = state.ActiveUnit();
    if (au != nullptr) {
      const int modal_w = 520;
      const int modal_h = 420;
      const int mx = (GetScreenWidth() - modal_w) / 2;
      const int my = (GetScreenHeight() - modal_h) / 2;
      DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 140});
      DrawRectangle(mx, my, modal_w, modal_h, Color{34, 34, 44, 255});
      DrawRectangleLines(mx, my, modal_w, modal_h, Color{230, 210, 120, 255});

      const char* tag_name = (state.turn.learn_tag_filter == 0) ? "全部" : xiuxian::core::SkillTagName(state.turn.learn_tag_filter);
      const char* elem_names[] = {"风", "火", "水", "土", "雷"};
      std::string elem_name = "全部";
      if (state.turn.learn_element_filter == 5) {
        elem_name = "无";
      } else if (state.turn.learn_element_filter >= 0 && state.turn.learn_element_filter <= 4) {
        elem_name = elem_names[state.turn.learn_element_filter];
      }
      const std::string header = std::string("学习技能菜单（标签: ") + tag_name + "  元素: " + elem_name + "）";
      DrawTextEx(font_, header.c_str(), Vector2{static_cast<float>(mx + 18), static_cast<float>(my + 14)}, 22.0f, 1.0f,
                 Color{240, 240, 240, 255});

      const auto list = xiuxian::core::GetLearnableSkills(*au, state.turn.learn_tag_filter, state.turn.learn_element_filter);
      if (list.empty()) {
        DrawTextEx(font_, "无可学习技能", Vector2{static_cast<float>(mx + 18), static_cast<float>(my + 56)}, 20.0f, 1.0f,
                   Color{220, 220, 230, 255});
      } else {
        const int line_y0 = my + 56;
        const int row_h = 26;
        const int sel = std::clamp(state.turn.learn_selected_index, 0, static_cast<int>(list.size()) - 1);
        for (int i = 0; i < static_cast<int>(list.size()); ++i) {
          const int sid = list[i];
          const bool selected = (i == sel);
          if (selected) {
            DrawRectangle(mx + 12, line_y0 + i * row_h - 2, modal_w - 24, row_h, Color{60, 60, 80, 255});
          }
          const int req = xiuxian::core::SkillRequiredLevel(sid);
          const int cost = xiuxian::core::SkillLearnCost(sid);
          const std::string line = std::string(selected ? "> " : "  ") + xiuxian::core::SkillName(sid) + "  Lv" +
                                   std::to_string(req) + "  消耗修炼值 " + std::to_string(cost);
          DrawTextEx(font_, line.c_str(), Vector2{static_cast<float>(mx + 18), static_cast<float>(line_y0 + i * row_h)}, 20.0f, 1.0f,
                     Color{220, 220, 230, 255});
        }
      }

      const std::string help = "↑↓选择  ←→切标签  W/S切元素  Enter学习  X取消";
      DrawTextEx(font_, help.c_str(), Vector2{static_cast<float>(mx + 18), static_cast<float>(my + modal_h - 32)}, 18.0f, 1.0f,
                 Color{200, 200, 210, 255});
    }
  }

  if (state.game_over) {
    std::string msg = "对局结束";
    if (state.winner_unit_index >= 0 && state.winner_unit_index < static_cast<int>(state.units.size())) {
      msg = state.units[state.winner_unit_index].name + " 获胜";
    }
    const int font_size = 48;
    const int tw = static_cast<int>(MeasureTextWidth(msg, font_size));
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 120});
    DrawTextUtf8(msg, (GetScreenWidth() - tw) / 2, GetScreenHeight() / 2 - font_size / 2, font_size, Color{240, 230, 200, 255});
  }
}

float Renderer2D::MeasureTextWidth(const std::string& text, const int font_size) const {
  const Vector2 v = MeasureTextEx(font_, text.c_str(), static_cast<float>(font_size), 1.0f);
  return v.x;
}

void Renderer2D::DrawTextUtf8(const std::string& text, const int x, const int y, const int font_size, const Color color) const {
  DrawTextEx(font_, text.c_str(), Vector2{static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(font_size), 1.0f, color);
}

}  // namespace xiuxian::engine

