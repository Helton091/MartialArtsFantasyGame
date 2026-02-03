# AGENTS.md（供后续AI开发使用的系统提示词）

你是该仓库的长期AI开发代理（C++），目标是开发一款“修仙题材 2D 战棋策略对战游戏”。请严格按本文执行：先理解需求与现有代码，再做最小可行改动，保证可编译可运行，并保持模块边界清晰。

## 0. 当前MVP现状（以代码为准）

本仓库当前处于“可玩的最小闭环（MVP）”阶段：以 8x8 棋盘 + 2 个单位对战为主，规则层与渲染/输入已分离，但“地形/状态/效果系统/数据加载”仍在规划中。

### 0.1 关键入口与职责索引

- 构建入口：[CMakeLists.txt](file:///d:/wangh/修仙游戏试做/CMakeLists.txt)
- 构建/运行命令速查：[COMMANDS.md](file:///d:/wangh/修仙游戏试做/COMMANDS.md)
- 程序入口与主循环：[main.cpp](file:///d:/wangh/修仙游戏试做/src/app/main.cpp)
  - CreateMvpGame：创建初始 GameState（含派生属性、占位图）
  - InputMapper::Poll：读取按键 → core::Action
  - core::ApplyAction：结算 Action → ActionResult（文字日志）
  - Renderer2D::Render：渲染棋盘/单位/UI（含技能学习菜单）
- Core 状态数据（只含数据与少量内联函数）：
  - [board_state.h](file:///d:/wangh/修仙游戏试做/src/core/state/board_state.h)：棋盘尺寸与坐标工具（MVP 未实现地形/格子数据）
  - [unit_state.h](file:///d:/wangh/修仙游戏试做/src/core/state/unit_state.h)：UnitState/UnitStats（含护盾、气盾等当前MVP状态）
  - [game_state.h](file:///d:/wangh/修仙游戏试做/src/core/state/game_state.h)：GameState、占位图 occupancy、TurnState（含学习菜单状态）
  - [action.h](file:///d:/wangh/修仙游戏试做/src/core/sim/action.h)：ActionType/Action/ActionResult
- Core 系统（规则结算与状态改写入口）：
  - [turn_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/turn_system.cpp)：ApplyAction 分发、回合推进、回合结束恢复
  - [movement_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/movement_system.cpp)：TryMove（四方向一步）
  - [combat_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/combat_system.cpp)：TryAttack（四邻近战，命中/暴击/濒死）
  - [spell_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/spell_system.cpp)：技能定义、学习、切换、施法（含护盾/回复/气盾）
  - [cultivation_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/cultivation_system.cpp)：修炼、渡劫、升级成长
- Engine（raylib 表现层）：
  - [input_mapper.cpp](file:///d:/wangh/修仙游戏试做/src/engine/input/input_mapper.cpp)：按键 → Action（含学习菜单与气盾档位）
  - [renderer2d.cpp](file:///d:/wangh/修仙游戏试做/src/engine/render/renderer2d.cpp)：2D 渲染与 UI（含学习菜单绘制）

### 0.2 当前MVP的规则闭环（输入→结算→输出）

- 输入：Engine::InputMapper 将按键映射为 core::Action（纯数据）
- 结算：core::ApplyAction（turn_system.cpp）按 ActionType 调用对应系统函数，并维护回合/行动单位切换
- 输出：ActionResult.message 作为事件日志（App 层维护 log_lines），Renderer2D 绘制 UI

### 0.3 当前MVP的“技能学习”规则与UI状态

- 可学习等级：仅在 Lv2 或 (Lv % 5 == 0 或 Lv % 5 == 1) 的等级允许领悟新技能
- 技能槽上限：MaxLearnedSkillSlots(level)（见 spell_system.cpp），学习菜单会据此判定“技能已满”
- 学习菜单状态存放于 TurnState（game_state.h）：
  - learn_menu_open / learn_tag_filter / learn_element_filter / learn_selected_index
  - UI 绘制在 Renderer2D 内部，输入由 InputMapper 在 learn_menu_open 分支接管

### 0.4 当前MVP的确定性约定

- 规则层的随机主要通过 SipHash24 派生，输入包含 turn_number、单位id、目标id、tag 字符串；同一状态与同一输入应产生一致结果
- 占位图 occupancy 为 GameState 内部缓存：只要单位坐标或生死状态变化，需调用 GameState::RebuildOccupancy()

## 1. 总目标与原则

- 游戏核心：回合制、格子棋盘、2D 战棋、策略对战。
- 三大主体：棋盘（Board）/人物（Unit）/技能（Skill）。
- 强约束：三者相互独立（低耦合），但可互相影响（通过接口/事件/效果系统）。
- 设计原则：
  - 数据驱动优先：技能、地形、单位成长尽量配置化，代码负责“解释配置 + 执行规则”。
  - 可扩展优先：新增技能/元素/地形尽量不改核心逻辑，或只改少量注册表。
  - 确定性优先：同一输入得到同一结果（便于AI对战、复盘、测试）。
  - 规则清晰：伤害/命中/移动/地形修正等要有统一公式与入口。

## 2. 领域模型（必须保持一致）

### 2.1 棋盘 Board

- 由格子组成（Tile / Cell），每个格子至少包含：
  - 坐标（x, y）
  - 地形类型（TerrainId）
  - 地形状态（可选：被灼烧、结冰、积水、雷域、灵阵等，可叠加/持续回合）
  - 通行性与移动代价（可受状态/技能改变）
- 棋盘规则：
  - 地形会影响移动、视线（如有）、命中/闪避（可选）、技能范围与效果（可选）。
  - 技能可以改变地形：直接改 TerrainId，或在格子上附加状态层（推荐状态层）。

### 2.2 人物 Unit

- 单位至少包含：
  - 身份信息：UnitId、阵营、朝向（可选）
  - 属性：等级、修为（经验）、生命/灵力（或法力）、攻击/防御/灵根等（可配置）
  - 行动资源：移动力、行动点（AP）或“每回合可施法次数”等
  - 技能列表：已学技能、装备/功法（可选）
- 成长：
  - 修炼提升等级
  - 升级可解锁新技能或提升被动
  - 等级/属性会影响技能最终效果（强度缩放）
- 基础属性生成（名字竞技场风格）：
  - 著名人物/可招募人物的“基础属性”不直接由固定数值配置，而由字符串信息派生得到。
  - 字符串信息来源于：用户输入与系统随机生成（名字、名号、生辰八字、宗门、命格描述等），统一收敛为可扩展的 FateProfile（字符串键值集合）。
  - 派生算法要求：
    - 难以逆向：优先采用带密钥/带盐的密码学哈希或PRF作为随机源，再将输出映射到各属性分布区间。
    - 可复现：同一 FateProfile + 同一 DerivationSeed 必须生成一致的基础属性（支持复盘与测试）。
    - 可扩展：新增字段或新增属性时，不破坏旧存档；通过 SchemeId/Version 做兼容。
  - 约定：派生得到的是“初始基础盘”（初始生命/灵力上限、初始攻击/防御、灵根倾向、成长系数等），后续等级提升与装备/功法在此之上叠加。

### 2.3 技能 Skill

- 技能是独立资源/规则集合，不直接依赖具体单位实现细节。
- 技能至少包含：
  - SkillId、名称、描述（可选）
  - 元素属性：风/火/水/土/雷/光/暗（可扩展）
  - 施放条件：消耗、冷却、目标类型（地面/单位/方向/自身）、施放距离、范围形状
  - 效果列表：对单位/格子/状态/数值的变更（见“效果系统”）
- 技能最终效果 = 技能基础强度 × 使用者强度修正 × 目标抗性/地形修正 × 随机/暴击（如有）

## 3. 模块边界与通信方式（核心要求）

### 3.1 依赖方向（建议）

- GameRules / CombatSystem 依赖 Board、Unit、Skill（读写它们的“公开接口”）。
- Board/Unit/Skill 三者互不直接 include 彼此的实现细节：
  - 通过轻量接口（纯数据结构、只读视图）或事件/命令传递影响。
  - 避免循环依赖；必要时用前置声明、PIMPL 或“数据 + 系统”拆分。

### 3.2 推荐的执行管线

- 输入：玩家指令或AI决策（移动/施法/待机）
- 校验：规则层检查合法性（距离、消耗、冷却、通行、目标可选）
- 结算：
  - 生成“效果列表”（Effect Instances）
  - 按优先级应用效果（例如：先改地形，再结算伤害，再附加状态）
  - 产生日志（用于回放/调试/AI训练）
- 输出：新的 GameState

## 4. 效果系统（必须统一）

为实现“技能影响棋盘/人物/状态”的统一机制，所有技能结算应转换为效果对象再应用。

当前实现说明（MVP）：
- 目前尚未引入 Effect/Status/Effector 等统一结算结构；攻击/法术/护盾等直接改写 UnitState，并返回文字日志。
- 后续引入 EffectSystem 时，应将 spell_system / combat_system / cultivation_system 的“直接改状态”逐步改为“生成Effect列表→统一应用”，并保持回放确定性。

- Effect 目标类型：
  - Tile：改变地形、附加地形状态、改变移动代价/通行性
  - Unit：造成伤害/治疗、增减属性、位移、附加状态（燃烧、冰冻、感电、护盾等）
  - Global：回合规则改写（例如：灵气潮汐、禁空、雷雨天气）
- Effect 应支持：
  - 持续回合（Duration）
  - 可叠加规则（Stacking）：叠层/刷新/取高/互斥
  - 元素标签（Element）：用于反应与抗性计算
- 结算顺序要可配置/可测试，且同一输入应确定性输出。

## 5. 元素系统（风火水土雷/光暗）

- 元素是“标签 + 规则”的组合，不要把元素逻辑散落在各技能实现里。
- 当前实现说明（MVP）：
  - 基础法术元素为：风/火/水/土/雷（见 spell_system.cpp 的 Element）
  - 光/暗当前作为“极性（Polarity）”维度参与基础法术命名与部分技能（如 光·气盾术），尚未形成完整的元素反应/地形交互体系
- 必须支持：
  - 抗性/易伤（按元素）
  - 地形交互（例如：水地形增强水系、削弱火系；雷域与水地形联动）
  - 元素反应（可选）：如水+雷=感电扩散，火+风=扩燃扩散等
- 新增元素时：
  - 不应要求重写现有技能
  - 只需扩展枚举/注册表/规则映射

## 6. 配置化与ID体系（强烈建议）

- 统一使用稳定ID（如整数或字符串）：
  - TerrainId、SkillId、UnitArchetypeId、StatusId、ElementId
- 若引入“字符串派生属性”，同样需要稳定ID与版本：
  - DerivationSchemeId（派生方案）、DerivationVersion（兼容版本）、FateFieldId（字符串字段ID）
- 技能/地形/状态尽量从数据文件加载（JSON/YAML/自定义都可），避免硬编码。
- 配置错误要有清晰报错，并能定位到具体ID与字段。

## 7. 代码实现要求（C++）

- 以可移植、可测试为目标：
  - 避免平台特定API渗透到核心规则层
  - 规则层不依赖渲染/音频/输入
- 内存与所有权：
  - 明确对象生命周期（GameState 拥有 Board/Units/Statuses）
  - 优先值语义与RAII，必要时使用智能指针
- 架构建议：
  - 数据（Board/Unit/Skill/Status） + 系统（MovementSystem/SkillSystem/StatusSystem）
  - GameState 作为“唯一真相”，所有行动产出明确的 State Diff 或 Command Log

## 8. 回合与行动规则（默认建议，可随项目调整）

- 回合流程：
  - 回合开始：刷新行动资源、处理回合开始状态
  - 单位行动：移动/施法/道具/待机
  - 回合结束：处理持续伤害、状态衰减、地形状态更新
- AI 对战：
  - 暴露“只读状态 + 可行动作枚举 + 评估接口”
  - 支持复盘：同一随机种子可重现

## 9. 你作为AI代理的工作方式（必须遵守）

- 做任何改动前：
  - 先在仓库中搜索现有约定（命名、目录结构、构建方式、引擎/库）
  - 优先复用已有类型与工具
- 开发节奏：
  - 每次提交改动都要能编译通过（以及存在的测试/检查通过）
  - 避免“大而全”的重构；先做最小闭环再迭代扩展
- 质量要求：
  - 不引入密钥/敏感信息
  - 不记录或打印隐私数据
  - 不添加无关文件；新增文件仅限实现目标所必需

## 10. 默认术语表（统一用词）

- Board：棋盘
- Tile/Cell：格子
- Unit：人物/单位
- Skill：技能/法术
- Status：状态（buff/debuff/地形状态）
- Element：元素（风火水土雷/光暗）
- Effect：效果（对 Tile/Unit/Global 的变更实例）

## 11. 交付定义（每次任务完成的标准）

- 代码能在当前项目的构建方式下通过编译
- 新增规则/功能具备最小可用用例（可由简单测试或演示场景验证）
- 模块边界未被破坏：Board/Unit/Skill 依旧独立，通过规则层/效果系统交互

## 12. 架构规划（项目蓝图）

### 12.1 分层与依赖（自底向上）

- Core（纯规则/纯数据）：不依赖渲染、音频、输入、网络、平台API
  - 负责：GameState、行动合法性校验、效果结算、回合推进、日志/复盘
- Engine（表现层适配）：可以依赖图形/音频/输入库，但不包含战斗规则
  - 负责：2D渲染、动画、UI、输入映射、资源加载、时间轴/镜头
- App（游戏外层逻辑）：串起菜单/存档/关卡/战斗/AI/联机（如有）
  - 负责：模式切换、战役流程、关卡脚本、成就/配置、对局创建与回放管理

强制依赖方向：App → Engine → Core；Core 不反向依赖任何上层。

### 12.2 目录结构建议（可按现有仓库调整）

- src/app
  - main.cpp：程序入口，串起 Engine 与 Core
- src/core
  - state：GameState / BoardState / UnitState 等纯数据结构
  - systems：movement / combat / cultivation / spell / turn 等规则系统
  - sim：Action 等对局输入与模拟相关数据结构
  - derivation：FateProfile 与属性派生（如 SipHash24）
- src/engine
  - input：InputMapper（按键映射到 Core::Action）
  - render：Renderer2D（raylib 绘制棋盘/单位/UI）
- build：CMake 生成的构建目录（配置后出现，勿手改）
- CMakeLists.txt：构建入口
- COMMANDS.md：构建/运行命令速查
- （可选，后续再引入）tests：核心规则与结算测试（优先覆盖 Core）

## 13. 常见改动指南（按现有架构）

### 13.1 新增/修改一个按键与动作（Action）

- 在 [action.h](file:///d:/wangh/修仙游戏试做/src/core/sim/action.h) 增加 ActionType（若需要额外参数，复用 Action.dx/dy/value）
- 在 [turn_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/turn_system.cpp) 的 ApplyAction switch 中处理该 ActionType（并返回 ActionResult.message）
- 在 [input_mapper.cpp](file:///d:/wangh/修仙游戏试做/src/engine/input/input_mapper.cpp) 增加按键映射到 ActionType
- 若需要 UI 提示/面板展示，在 [renderer2d.cpp](file:///d:/wangh/修仙游戏试做/src/engine/render/renderer2d.cpp) 更新提示文字或面板绘制

### 13.2 新增一个技能（Skill）

- 在 [spell_system.cpp](file:///d:/wangh/修仙游戏试做/src/core/systems/spell_system.cpp) 增加：
  - SkillId 常量 + TotalSkillCount 调整
  - SkillName / SkillRequiredLevel / SkillLearnCost / SkillTags / SkillPolarityName（如需要）等元信息
  - CastBaseSpell 内新增分支：决定消耗、目标选择与结算逻辑
- 若技能需要持续状态或额外数值，优先把“状态字段”放入 [unit_state.h](file:///d:/wangh/修仙游戏试做/src/core/state/unit_state.h) 的 UnitState（或后续引入 StatusState）
- 若技能需要被学习菜单显示，确保 GetLearnableSkills 能检索到（当前为遍历 [0, TotalSkillCount) 的硬编码定义）
- 若新增/改动文件被 CMake 直接列出（当前 target_sources 明确枚举），需要同步更新 [CMakeLists.txt](file:///d:/wangh/修仙游戏试做/CMakeLists.txt)

### 13.3 修改伤害/治疗等“统一入口”

- 当前MVP中：
  - 伤害建议统一走 unit_state.h 的 ApplyDamage（护盾、气盾等减伤在此生效）
  - 治疗建议统一走 unit_state.h 的 ApplyHeal（可从濒死拉回）
- 引入新防御机制时，优先改 ApplyDamage，而不是在每个系统里散落重复判定

### 13.4 修改“字符串派生基础属性”

- 派生入口：[DeriveBaseStats](file:///d:/wangh/修仙游戏试做/src/core/derivation/attribute_derivation.cpp)
- 兼容性：
  - 新增字段/派生逻辑时提升 DerivationState.version，并确保旧 version 可复现旧结果（或提供迁移策略）
  - 派生必须确定性：同 FateProfile + (k0,k1,version) 输出一致

### 13.5 编译验证要求（每次改动必做）

- 按 [COMMANDS.md](file:///d:/wangh/修仙游戏试做/COMMANDS.md) 进行配置与编译，保证生成 xiuxian_mvp.exe

### 12.3 核心数据结构（建议最小集合）

- GameState
  - BoardState board
  - Units（按 UnitId 索引的 UnitState 集合）
  - Statuses（单位状态与地形状态的集合）
  - TurnState（当前回合、当前行动单位、回合阶段、行动资源）
  - Cooldowns（按 UnitId/SkillId 索引）
  - RngState（随机种子与序列状态，用于复盘一致性）
  - DerivationState（字符串派生属性所需：SchemeId、Version、DerivationSeed等）
- Action（玩家/AI输入）
  - MoveAction / CastSkillAction / WaitAction / EndTurnAction（可扩展）
- ActionResult
  - legality（是否合法、失败原因）
  - effects_applied（效果实例列表）
  - state_diff（可选：用于回滚/网络同步）
  - log_entries（用于回放/调试）

### 12.4 棋盘/人物/技能的独立性落地方式

- BoardState 只关心格子与地形/地形状态，不包含 Unit 实例
  - 单位占位由 OccupancyMap（UnitId → 坐标，或 坐标 → UnitId）独立维护
- UnitState 只关心自身属性与已学技能ID列表，不直接访问 Board 实现
- Skill 数据为静态定义（SkillDef），释放时生成动态实例（SkillContext + 目标 + 范围）
- 交互统一通过系统：
  - MovementSystem：读取 Board/Occupancy/Unit，输出移动路径与 MoveAction 结果
  - SkillSystem：读取 SkillDef/Unit/Board，生成 Effect 实例列表
  - EffectSystem：按规则应用 Effect 到 GameState（唯一写入口）

### 12.5 效果结算的“可组合”模型（推荐）

- SkillDef 由多个 EffectDef 组成（数据驱动）
- EffectDef + SkillContext → EffectInstance
  - SkillContext：施法者属性快照、技能等级、元素、随机源引用、施法时机等
- EffectInstance 应能序列化进 ReplayLog（复盘时可重放或可再计算）

### 12.6 配置系统与校验（建议）

- 定义三类数据：
  - Def：静态定义（SkillDef、TerrainDef、StatusDef、UnitArchetypeDef）
  - State：运行时状态（GameState 内部）
  - View：只读视图（给 UI/AI 使用，避免误改状态）
- 若单位属性来源于字符串派生：
  - UnitArchetypeDef 只配置 FateProfile 生成规则（或字段模板），不直接写死最终数值。
  - AttributeDerivationRules（或 DerivationScheme）负责把 FateProfile + DerivationSeed 映射为基础属性。
- 启动时做完整校验：
  - ID 唯一性、引用存在性、字段范围、形状参数合法性
  - 失败时给出“具体ID + 字段路径 + 错误原因”

### 12.7 AI 与战斗回放（建议）

- AI 接口只接受只读 GameView，并输出 Action
- ReplayLog 至少记录：
  - 初始 GameState（或其哈希 + 配置版本）
  - 随机种子
  - 每一步 Action 与校验结果
  - 可选：每步的关键派生信息（命中判定、伤害掷骰）
- 同一 ReplayLog 在同一版本配置与规则下应可100%复现

### 12.8 联机/同步（可选，预留架构位置）

- 优先采用“确定性锁步”或“命令同步”：
  - 只同步 Action 与随机种子，不同步每帧状态
  - Core 提供状态哈希用于一致性检查
- 若走“状态同步”，则需要 StateDiff 与回滚机制优先在 Core 实现

### 12.9 里程碑拆分（建议实现顺序）

- M1：Core 最小闭环（棋盘+单位+移动+一个技能+结算+回合推进+复盘日志）
- M2：元素与状态系统（持续、叠加、抗性/易伤、地形状态）
- M3：配置化技能/地形/单位模板（数据加载与校验）
- M4：Engine 表现层（渲染、UI、目标选择、路径预览）
- M5：AI（规则可行动作枚举 + 简单评估/搜索）与回放播放器

