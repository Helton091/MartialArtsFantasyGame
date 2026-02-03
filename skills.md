# 技能定义（当前代码实现的唯一汇总）

本文件总结当前项目里所有“技能/能力”（玩家可触发的行为，以及由其引发的结算），并约定：**今后新增技能或修改技能规则时，必须同步更新本文件**。

## 0. 全局回合规则

实现位置：[`EndTurn`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/turn_system.cpp#L88-L112)

- 每次回合结束（切换阵营行动前），所有存活单位回复：
  - 气血：`+ max(1, qi_xue_max / 30)`（不超过上限）
  - 真元：`+ max(1, zhen_yuan_max / 12)`（不超过上限）
- 若单位开启了“光·气盾术”，回合结束时会先尝试支付维持消耗：
  - `cost = 档位 * (2 + level / 5)`（`level = max(1, level)`）
  - 若真元不足以支付 `cost`：气盾术自动关闭（档位归零）

## 1. 基础法术（10 个）

实现位置：
- `BaseSkillName / AssignBaseSkill / CastBaseSpell`：[spell_system.cpp](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/spell_system.cpp)

学习需求：
- 所需等级：`1`
- 标签：攻击类（`SkillTag_Attack`）

### 1.1 SkillId 编码与命名

- 极性（Polarity）
  - 光（Guang）= 0
  - 暗（An）= 1
- 元素（Element）
  - 风=0，火=1，水=2，土=3，雷=4
- `base_skill_id = polarity * 5 + element`
- 名称格式：`{光/暗}·基础{风/火/水/土/雷}法术`

| base_skill_id | 名称 |
|---:|---|
| 0 | 光·基础风法术 |
| 1 | 光·基础火法术 |
| 2 | 光·基础水法术 |
| 3 | 光·基础土法术 |
| 4 | 光·基础雷法术 |
| 5 | 暗·基础风法术 |
| 6 | 暗·基础火法术 |
| 7 | 暗·基础水法术 |
| 8 | 暗·基础土法术 |
| 9 | 暗·基础雷法术 |

### 1.2 获取方式（角色创生时自动赋予）

实现位置：[`AssignBaseSkill`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/spell_system.cpp#L111-L139)

- 极性：比较 `灵根.光` 与 `灵根.暗`
  - `光 >= 暗`：取“光”
  - 否则：取“暗”
- 元素：从 `风/火/水/土/雷` 中取数值最大的那一个
  - 若并列最大，按代码遍历顺序优先：风 > 火 > 水 > 土 > 雷

### 1.3 施放规则（CastBaseSpell）

触发方式：按键 `X` → `ActionType::CastBaseSpell`（见 [action.h](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/sim/action.h) / [input_mapper.cpp](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/engine/input/input_mapper.cpp#L11-L34)）。

实现位置：[`CastBaseSpell`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/spell_system.cpp#L243-L347)

- 目标：仅能对“四邻”（上/下/左/右）中的**敌方存活单位**施放
  - 选择顺序固定：上 → 下 → 左 → 右
  - 若四邻无敌方目标：失败返回“`四邻无可施法目标`”
- 消耗：施放成功后消耗 `1` 点移动力（`yi_dong_li -= 1`）
- 真元消耗：
  - 施放成功后消耗 `10` 点真元（`zhen_yuan -= 10`）
  - 若真元不足：失败返回“`真元不足`”
- 法术伤害（Raw）：
  - `raw = max(1, 6 + 3 * max(1, 等级) + 对应元素灵根 / 6)`
- 伤害减免（魔抗）：
  - `final = max(1, raw - max(0, 目标.mo_kang))`
- 闪避/暴击：
  - 闪避判定：
    - `eff_dodge = clamp(目标.shan_bi + clamp(目标等级 - 施法者等级, -20, 20) * 5, 0, 90)`
    - 若被闪避：不造成伤害
  - 暴击判定：
    - `eff_crit = clamp(施法者.bao_ji + clamp(施法者等级 - 目标等级, -20, 20) * 5, 0, 90)`
    - 若暴击：最终伤害 `* 2`
- 额外效果（扰乱渡劫）：
  - 若目标 `pending_du_jie == true`：目标 `du_jie_wait_turns += 1`（至少为 1）
  - 事件文本追加“`渡劫受扰，顺延一回合`”
- 备注：
  - 当前版本无冷却

### 1.4 切换技能（CycleSkill）

触发方式：按键 `Z`（切换到下一个已掌握技能）。

- 若已掌握技能数为 `n`，则当前技能在 `n` 个技能里循环切换
- 切换不消耗移动力/真元/修炼值

## 2. 学习技能

实现位置：[`LearnSkill`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/spell_system.cpp#L193-L241)

触发方式：
- `L`：打开/关闭“学习技能菜单”
- 菜单内：`↑/↓` 选择、`←/→` 切换标签筛选、`W/S` 切换元素筛选、`Enter` 确认学习、`X` 取消

- 最大可掌握技能数：
- 仅在特定等级允许领悟新技能：
  - 等级为：`1, 2, 5, 6, 10, 11, 15, 16, ...` 时可以学习新技能
  - 等价条件：`level == 2 || (level % 5 == 0) || (level % 5 == 1)`（`level = max(1, level)`）
  - 其他等级打开菜单会显示“无可学习技能”
- 最大可掌握技能数（上限随可学习等级段增长）：
  - `cap = (level / 5) * 2 + ((level % 5) >= 1 ? 1 : 0) + (level >= 2 ? 1 : 0)`（`level = max(1, level)`）
- 当前版本可学习技能列表：
  - 基础法术（10 个，所需等级 `1`，标签：攻击类）
  - 2 级技能（4 个，所需等级 `2`，标签：回复类/防御类）
  - 5 级技能（1 个，所需等级 `5`，标签：防御类）
  - 满足 `所需等级 <= 当前等级` 且未掌握的技能才可学习
- 学习消耗：
  - `1` 点移动力
  - `20` 点修炼值（所有可学习技能当前统一为 `20`）

## 3. 2 级技能（4 个）

实现位置：[`CastBaseSpell / SkillName / SkillRequiredLevel / SkillTags`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/spell_system.cpp)

| skill_id | 名称 | 所需等级 | 标签 | 元素 |
|---:|---|---:|---|---|
| 10 | 光·基础回复术 | 2 | 回复类 | 无 |
| 11 | 光·基础护盾术 | 2 | 防御类 | 无 |
| 12 | 暗·基础回复术 | 2 | 回复类 | 无 |
| 13 | 暗·基础护盾术 | 2 | 防御类 | 无 |

### 3.1 施放（与基础法术共用 X 键）

- `X` 会施放当前已切换到的技能（见 `Z` 切换技能）
- 真元消耗：`10`
- 移动力消耗：`1`
- 光/暗·基础回复术：
  - 目标：自己
  - 回复量：`max(1, 10 + 4 * level + 极性灵根 / 6)`（不超过气血上限）
- 光/暗·基础护盾术：
  - 目标：自己
  - 护盾量：`max(1, 12 + 5 * level + 极性灵根 / 6)`
  - 持续：`2` 次回合结束后衰减（`shield_turns` 归零时护盾清空）

## 4. 5 级技能（1 个）

| skill_id | 名称 | 所需等级 | 标签 | 元素 |
|---:|---|---:|---|---|
| 14 | 光·气盾术 | 5 | 防御类 | 无 |

### 4.1 施放（与基础法术共用 X 键）

- `X` 会施放当前已切换到的技能（见 `Z` 切换技能）
- 目标：自己
- 结算：
  - 若当前未开启：开启气盾术，默认档位为 `1`
  - 若当前已开启：关闭气盾术（档位归零）
- 消耗：施放成功后消耗 `1` 点移动力
- 维持消耗：见“全局回合规则”（回合结束自动扣除，真元不足则自动关闭）

### 4.2 减伤规则（作用于受到的伤害）

- 触发条件：`qi_shield_active == true`
- 减伤数值（平减）：
  - `tier = clamp(qi_shield_tier, 1, 3)`
  - `lv = max(1, level)`
  - `bonus = max(0, 灵根.光) / 50`
  - `reduction = tier * (1 + lv / 5) + bonus`
- 结算顺序：
  - 先气盾减伤（最低仍保留 `1` 点伤害）
  - 再由“护盾术”的护盾值吸收
  - 余量再扣气血

### 4.3 挡位调节

- 当气盾术开启时，可用数字键调整挡位：
  - `1/2/3`：将气盾术设为档位 1/2/3

## 5. 普通攻击

实现位置：[`TryAttack`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/combat_system.cpp#L25-L107)

- 目标：仅能攻击“四邻”（上/下/左/右）中的**存活单位**
  - 选择顺序固定：上 → 下 → 左 → 右
  - 若四邻无目标：失败返回“`四邻无可攻击目标`”
- 消耗：攻击尝试会消耗 `1` 点移动力（无论是否被闪避）
- 闪避：
  - 随机：`dodge_roll = Roll % 100`
  - 有效闪避率：
    - `eff_dodge = clamp(目标.shan_bi + clamp(目标等级 - 攻击者等级, -20, 20) * 5, 0, 90)`
  - 若 `dodge_roll < eff_dodge`：攻击被闪避，不造成伤害
- 伤害（物理）：
  - `dmg = max(1, 攻击者.gong - 目标.fang / 2)`
- 暴击：
  - 随机：`crit_roll = Roll % 100`
  - 有效暴击率：
    - `eff_crit = clamp(攻击者.bao_ji + clamp(攻击者等级 - 目标等级, -20, 20) * 5, 0, 90)`
  - 若暴击：`dmg *= 2`
- 额外效果（扰乱渡劫）：
  - 与基础法术相同：若目标在等待渡劫，则 `du_jie_wait_turns += 1`（至少为 1）

## 5. 修炼

实现位置：[`Cultivate`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/cultivation_system.cpp#L68-L96)

- 前置条件：
  - 不能处于“等待渡劫”（`pending_du_jie == false`）
  - 当前移动力 `yi_dong_li > 0`
- 结算：
  - 令 `n = 当前 yi_dong_li`
  - `yi_dong_li = 0`
  - `xiu_lian += n`
- 达标提示（不自动渡劫）：
  - 需要修炼值：`RequiredXiuLianForLevel(level) = 10 + 8l + 2l^2`（`l = max(1, level)`）
  - 若 `xiu_lian >= req`：事件文本追加“`可渡劫`”

## 6. 渡劫

实现位置：[`StartTribulation`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/cultivation_system.cpp#L98-L124)、[`ResolveTribulationsForFaction`](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/cultivation_system.cpp#L126-L199)

### 4.1 选择渡劫（StartTribulation）

- 前置条件：
  - 未处于等待渡劫（`pending_du_jie == false`）
  - `xiu_lian >= RequiredXiuLianForLevel(level)`
  - **必须行动力满**：`yi_dong_li == yi_dong_li_max`
- 结算：
  - `pending_du_jie = true`
  - `du_jie_wait_turns = 1`
  - `yi_dong_li = 0`
- 文本：`选择渡劫，将于下回合开始结算`

### 4.2 结算天雷（ResolveTribulationsForFaction）

- 倒计时：
  - 每当轮到该阵营结算时，若 `du_jie_wait_turns > 0` 则 `--du_jie_wait_turns`
  - 直到 `du_jie_wait_turns == 0` 才真正落雷结算
  - 普通攻击/基础法术命中目标时，若目标在等待渡劫，会将 `du_jie_wait_turns += 1`（即“顺延一回合”）
- 天雷道数：
  - `strikes = 1 + floor(max(1, level) / 2)`
- 单道天雷伤害（雷法）：
  - `base = 10 + 5 * max(1, level)`
  - `var = [0, 8 + 2 * level]` 的确定性随机（基于回合数与单位 id）
  - `raw = base + var`
  - `eff = max(0, raw - mo_kang)`（渡劫天雷也会被魔抗减免）
- 成败：
  - 若气血归零：`渡劫失败，身死道消`
  - 若存活：
    - `xiu_lian -= req`
    - `level += 1`
    - 应用成长（hp/gong/fang/mo_kang/shan_bi/bao_ji/zhen_yuan/yi_dong_li_max/灵根等提升）：见 [ApplySuccessGrowth](file:///d:/wangh/%E4%BF%AE%E4%BB%99%E6%B8%B8%E6%88%8F%E8%AF%95%E5%81%9A/src/core/systems/cultivation_system.cpp#L37-L66)
    - 文本：`渡劫成功，境界提升至 Lv{level}`
- 备注：
  - 渡劫天雷不走普通攻击的闪避/暴击流程（即不可闪避、无暴击）
