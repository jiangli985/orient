# Orient

Orient 是一款用 C++20 和 raylib 编写的东方风格纵版弹幕射击游戏。你将操控博丽灵梦挑战七个关卡，穿过三波花雨，躲开双人夹击、螺旋弹幕和弯曲激光。灵梦会自动射击，四个阴阳玉会发射追踪灵符，你可以专心躲弹。

[编译运行](#在-windows-上运行) · [操作](#操作) · [项目结构](#项目结构) · [常见问题](#常见问题)

![第一关 Lily 实机画面，灵梦在花雨弹幕中射击，右侧显示生命、卡片和用时](docs/gameplay.png)

## 在 Windows 上运行

准备好 Git、CMake 和 Visual Studio 的「使用 C++ 的桌面开发」工作负载。项目使用的 raylib 要求 **CMake 3.25 或更高版本**。下列命令已在 Windows x64、Visual Studio 2026 和 CMake 4.4.4 上验证。

在 PowerShell 中进入存放项目的目录，执行以下命令。已经克隆过的读者可以直接在项目根目录从第三行开始。

```powershell
git clone https://github.com/jiangli985/orient.git
cd orient
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target game --parallel
.\build\Release\game.exe
```

如果使用 Visual Studio 2022，把第三行的生成器名称改为 `"Visual Studio 17 2022"`。首次配置时，CMake 会从课程镜像下载 raylib 的 `trimmed-6.2` 版本。

## 操作

| 按键 | 作用 |
| --- | --- |
| `Enter` / `Z` | 在选人界面出发 |
| 方向键 / `W A S D` | 移动 |
| 按住 `Shift` | 降至常速的 40%，让阴阳玉向内收拢 |
| `X` | 消耗一张无敌卡，获得 3 秒无敌 |
| `Enter` / `Z` / `R` | 在结算界面返回选人界面 |
| `Esc` | 退出游戏 |

调试时可按 `F` 切换无敌状态，按 `H` 模拟受击。无敌期间模拟受击也不会扣血。

## 躲弹与通关

- **盯住灵梦中心的红点。** 受击判定半径只有 1 像素。弹幕密集时按住 `Shift`，用小幅移动穿过缝隙。
- **看到红色细线就提前让开。** 激光有 0.8 秒预警，亮起后才会造成伤害。
- **把卡留给难关。** 开局有 5 点生命、3 张复活卡和 3 张无敌卡。受击后有 2 秒无敌，生命耗尽会自动消耗一张复活卡并回满生命。进入下一关时生命回满，两种卡都不会补充。

<details>
<summary>最终关打空血条后，怎样才能通关？</summary>

在 Okina EX 的最后阶段「Secret Ring」，圆环下方有一个左右摆动的缺口。打空血条后，沿缺口靠近敌人，进入距其中心 70 像素以内即可结束战斗。

</details>

## 项目结构

源码都在项目根目录。下图把同名的 `.cpp` 和 `.h` 文件列在同一行。

```text
orient/
├── CMakeLists.txt                     构建配置、raylib 依赖和资源复制
├── main.cpp                           窗口初始化与主循环
├── ui.cpp             ui.h            选人、战斗画面、状态栏和结算
├── game.cpp           game.h          关卡流程、敌人配置和胜负判定
├── player.cpp         player.h        自机移动、射击、无敌和复活
├── enemy.cpp          enemy.h         敌人移动、动画和攻击阶段
├── attack.cpp         attack.h        发射模式与各阶段的弹幕组合
├── motion.h                           敌人与子弹的运动轨迹
├── spellManager.cpp   spellManager.h  子弹、激光和命中特效
├── collision.cpp      collision.h     自机与敌人的受击判定
├── audio.cpp          audio.h         背景音乐与音效
├── asset/
│   ├── audio/                         音乐、音效和来源说明
│   ├── sprite_sheets/                 自机与敌人动画图集
│   ├── reimu_blocks/                  灵符、子弹和命中特效贴图
│   └── *.png                          背景、边框和阴阳玉等贴图
├── docs/
│   └── gameplay.png                   实机截图
└── README.md                          项目说明
```

### 战斗中的一帧

`main.cpp` 每帧先调用 `UI::update()`，再调用 `UI::draw()`。战斗中，`Game` 先更新自机，再更新敌人，双方发射的子弹都由 `SpellManager` 管理。

```mermaid
flowchart LR
    subgraph Actors["① 角色行动"]
        direction TB
        Game["Game::update<br/>推进关卡时间"] --> Player["Player<br/>移动与自动射击"]
        Player --> Enemy["Enemy 与 Attack<br/>移动并按阶段发弹"]
    end
    subgraph Combat["② 弹幕与判定"]
        direction TB
        Spells["SpellManager<br/>更新双方子弹和激光"] --> Hit["collision.cpp<br/>检测双方是否命中"]
        Hit --> Result["Game<br/>结算伤害与关卡进度"]
    end
    subgraph Output["③ 声音与画面"]
        direction TB
        Audio["audio::update<br/>更新背景音乐"] --> Draw["UI::battle<br/>绘制角色和弹幕"]
        Draw --> Hud["UI::hud<br/>绘制右侧状态栏"]
    end
    Actors --> Combat --> Output

    classDef view fill:#432239,stroke:#b87990,color:#fff1d5
    classDef combat fill:#20364e,stroke:#719fc6,color:#e3f2ff
    classDef logic fill:#19443c,stroke:#63b69b,color:#e5fff2
    class Game,Player,Enemy combat
    class Spells,Hit,Result logic
    class Audio,Draw,Hud view
    style Actors fill:transparent,stroke:#719fc6
    style Combat fill:transparent,stroke:#63b69b
    style Output fill:transparent,stroke:#b87990
```

### 从哪里改起

| 想调整的内容 | 相关代码 |
| --- | --- |
| 关卡顺序、敌人血量和阶段 | [game.cpp](game.cpp) |
| 弹幕形状、发射间隔和运动轨迹 | [attack.cpp](attack.cpp)、[motion.h](motion.h) |
| 自机移动、射击和卡片 | [player.cpp](player.cpp)、[player.h](player.h) |
| 子弹更新、激光预警和碰撞判定 | [spellManager.cpp](spellManager.cpp)、[collision.cpp](collision.cpp) |
| 右侧状态栏、选人和结算界面 | [ui.cpp](ui.cpp) |
| 背景音乐循环位置和音效音量 | [audio.cpp](audio.cpp) |

## 常见问题

**配置时无法下载 raylib**

如果已有 `trimmed-6.2` 版本的源码，把下面的路径换成包含 raylib 顶层 `CMakeLists.txt` 的目录，执行后再运行上面的构建命令。

```powershell
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_RAYLIB="D:/libs/raylib6_2"
```

**移动游戏后没有贴图或声音**

构建时会把 `asset` 复制到 `game.exe` 旁边。移动游戏时请保留整个同级 `asset` 目录。音乐和音效的来源见[音频说明](asset/audio/CREDITS.md)。

**中文显示异常**

游戏直接从 `C:\Windows\Fonts` 加载黑体（`simhei.ttf`）、楷体（`simkai.ttf`）和 Georgia（`georgia.ttf`）。如果缺少中文字体，请检查 Windows 的中文补充字体是否已安装。
