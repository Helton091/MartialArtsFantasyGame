# 命令速查（构建 / 运行 / 说明）

本文件用于集中记录本项目常用命令与含义。

## 1. 生成构建目录（配置）

在项目根目录执行：

```powershell
cmake -S . -B build
```

- 含义：用 CMake 配置工程，把生成文件输出到 `build/`
- 说明：首次执行会通过 FetchContent 拉取并构建 raylib（需要联网）

## 2. 编译

```powershell
cmake --build build -j
```

- 含义：编译 `build/` 目录下的工程（并行编译）
- 输出：生成 `build/xiuxian_mvp.exe`

## 3. 运行可执行文件

### 3.1 PowerShell（推荐）

```powershell
.\build\xiuxian_mvp.exe
```

或：

```powershell
& ".\build\xiuxian_mvp.exe"
```

### 3.2 CMD

```bat
build\xiuxian_mvp.exe
```

## 4. 常见问题

### 4.1 `cannot open output file xiuxian_mvp.exe: Permission denied`

- 含义：正在运行的 `xiuxian_mvp.exe` 占用了文件，链接器无法覆盖写入
- 处理：关掉游戏窗口后重新编译，或在 PowerShell 执行：

```powershell
Stop-Process -Name xiuxian_mvp -Force -ErrorAction SilentlyContinue
```

### 4.2 `'-' 不是内部或外部命令...`

- 含义：复制命令时把列表前缀 `-` 一起复制进终端了
- 处理：确保命令行开头不是 `-`，例如要运行的是 `.\build\xiuxian_mvp.exe`

## 5. 游戏内按键（当前 MVP）

- 方向键：移动（消耗 1 点移动力）
- Space：普通攻击（消耗 1 点移动力）
- X：施放基础法术（消耗 1 点移动力，按最强灵根自动获得）
- Z：切换当前技能
- L：学习技能（消耗 1 点移动力与修炼值）
- C：修炼（花费全部剩余行动力，按次数累积修炼值）
- T：渡劫（修炼值达标后可选，下回合开始结算天雷与成败）
- F11：全屏/退出全屏（也支持 Alt+Enter）
- Enter：结束回合
- R：重置对局
