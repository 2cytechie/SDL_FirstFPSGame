# SDLFirstGame

![游戏菜单](img/Menu.png)

**一款基于 SDL2 开发的 2D 横版动作生存游戏**

[Made with SDL2](https://www.libsdl.org/)
[Language](https://isocpp.org/)
[License](LICENSE)

## 游戏简介

《SDLFirstGame》是一款 2D 横版动作生存游戏，玩家需要操控角色在怪物的重重包围中杀出一条血路，完成多个关卡的挑战。游戏包含完整的场景切换、流畅的角色控制、精确的碰撞检测和刺激的战斗系统，并内置关卡编辑器，让你可以创造属于自己的挑战！

## 游戏特性

- **6 个可选角色** - Sprites、Pexel、Soldier、Fighter、Samurai、Martial，每个角色都有独特的动画
- **多关卡系统** - 4 个精心设计的关卡，难度递进
- **丰富的敌人种类** - FlyingEye、Goblin、Mushroom、Skeleton、Slime、Ninja、Minotaur 等 10 种敌人
- **流畅的战斗系统** - 普通攻击、二段跳、冲刺闪避
- **完整音效** - 背景音乐、攻击音效、跳跃音效等沉浸式音频体验
- **内置关卡编辑器** - 可视化编辑敌人和物品位置，自定义你的关卡
- **摄像机系统** - 平滑跟随玩家的 2D 摄像机
- **状态机 AI** - 敌人和玩家都使用状态机管理行为逻辑

## 🎮 游戏截图

![游戏截图](img/GameOn.png)

![游戏操作说明界面](img/PlayingInstrution.png)

## 🎯 操作说明

### 基础操作

|     操作    |           按键           |
| :-------: | :--------------------: |
|    左右移动   |    A / D 或 ← / → 方向键   |
| 跳跃（支持二段跳） |     空格 / W / ↑ 方向键     |
|    冲刺闪避   | Left Shift / S / ↓ 方向键 |
|     攻击    |          鼠标左键          |
| 确认 / 进入场景 |           回车键          |
|    菜单选择   |    ↑ / ↓ 方向键 或 W / S   |

### 编辑模式操作

|  操作  |       按键      |
| :--: | :-----------: |
| 选中元素 |     鼠标左键点击    |
| 移动元素 |    方向键或鼠标拖动   |
| 缩放元素 | + 键放大 / - 键缩小 |
| 删除元素 | Backspace 退格键 |
| 平移视图 |     鼠标右键拖动    |
| 保存关卡 |      回车键      |

## 🛠️ 技术栈

### 核心库

- **[SDL2](https://github.com/libsdl-org/SDL)** - 跨平台多媒体开发库
- **[nlohmann/json](https://github.com/nlohmann/json)** - 现代 C++ JSON 库

### SDL2 扩展库

- **SDL\_ttf** - TrueType 字体渲染
- **SDL\_image** - 多种图像格式加载（PNG、JPG 等）
- **SDL\_mixer** - 多通道音频混合和播放

### 开发语言

- **C++** - 面向对象的系统级编程语言

## 项目结构

```
FirstSDLGame/
├── img/                          # README 截图资源
│   ├── GameOn.png
│   ├── Menu.png
│   └── PlayingInstrution.png
├── SDLFirstGame/                # 游戏主项目目录
│   ├── Thirdparty/              # 第三方库
│   │   ├── SDL2/                # SDL2 核心库
│   │   ├── SDL2_image/          # 图像扩展
│   │   ├── SDL2_mixer/          # 音频扩展
│   │   ├── SDL2_ttf/            # 字体扩展
│   │   └── nlohmann/            # JSON 库
│   ├── resources/               # 游戏资源
│   │   ├── background/          # 背景和场景物品
│   │   ├── level/               # 关卡 JSON 文件
│   │   ├── monster/             # 敌人精灵图
│   │   ├── player/              # 玩家角色精灵图
│   │   ├── sound/               # 音效和音乐
│   │   ├── IPix.ttf             # 游戏字体
│   │   └── Icon.ico             # 程序图标
│   ├── main.cpp                 # 程序入口，主循环
│   ├── scene_mgr.h              # 场景管理器
│   ├── menu_scene.h/cpp         # 主菜单场景
│   ├── game_on_scene.h/cpp      # 游戏主场景
│   ├── instruction_scene.h/cpp  # 操作说明场景
│   ├── game_over_scene.h/cpp    # 游戏结束场景
│   ├── edit_scene.h/cpp         # 关卡编辑场景
│   ├── player.h/cpp             # 玩家角色类
│   ├── enemy.h/cpp              # 敌人基类
│   ├── enemy_ins.h              # 敌人实例（各种敌人定义）
│   ├── character.h/cpp          # 角色基类
│   ├── item.h/cpp               # 场景物品类
│   ├── animation.h              # 动画系统
│   ├── camera.h/cpp             # 摄像机系统
│   ├── collision_mgr.h/cpp      # 碰撞检测管理器
│   ├── collision_box.h          # 碰撞盒
│   ├── collision_layer.h        # 碰撞层
│   ├── level_mgr.h/cpp          # 关卡管理器
│   ├── res_mgr.h/cpp            # 资源管理器（单例）
│   ├── state_machine.h/cpp      # 状态机
│   ├── state_node.h             # 状态节点基类
│   ├── player_state_node.h/cpp  # 玩家状态节点
│   ├── enemy_state_node.h/cpp   # 敌人状态节点
│   ├── singleton.h              # 单例模板
│   ├── vector2.h                # 2D 向量类
│   ├── timer.h                  # 计时器
│   ├── text.h                   # 文本渲染
│   └── util.h                   # 工具函数
├── SDLFirstGame.sln             # Visual Studio 解决方案
└── README.md                    # 项目说明文档
```

## 架构设计

### 设计模式

- **单例模式 (Singleton)** - 资源管理器、场景管理器等全局唯一对象
- **状态模式 (State Pattern)** - 玩家和敌人的行为状态机（Idle、Run、Jump、Attack、Hit、Death）
- **场景管理模式** - 多场景切换系统

### 核心系统

|   模块  |                     说明                     |
| :---: | :----------------------------------------: |
|  场景系统 |          管理菜单、游戏、说明、结束、编辑等多个场景的切换          |
|  动画系统 |             基于精灵图的帧动画，支持动画速率和缩放            |
|  摄像机  |              2D 滚动摄像机，平滑跟随玩家移动             |
|  碰撞系统 | 基于 AABB 的碰撞检测，分为 HitBox（攻击盒）和 HurtBox（受击盒） |
|  资源管理 |             统一管理纹理、音效、字体，避免重复加载            |
| AI 系统 |            敌人使用状态机实现巡逻、追击、攻击等行为            |
|  关卡系统 |            JSON 格式存储关卡配置，支持动态加载            |

## 编译运行

### 环境要求

- Windows 10/11
- Visual Studio 2019/2022（推荐）
- 支持 C++17 及以上标准

### 编译步骤

1. **克隆仓库**
   ```bash
   git clone https://github.com//2cytechie/SDL_FirstFPSGame
   cd FirstSDLGame
   ```
2. **打开解决方案**
   - 双击 `SDLFirstGame.sln` 用 Visual Studio 打开
3. **配置项目**
   - 选择 Release / x86 或 x64 配置
   - 确保第三方库路径配置正确（项目已包含在 `Thirdparty/` 目录下）
4. **编译运行**
   - 按 `F5` 或点击「本地 Windows 调试器」开始编译运行

### 注意事项

- 所有必需的 DLL 文件（SDL2.dll、SDL2\_image.dll、SDL2\_mixer.dll、SDL2\_ttf.dll）已放置在项目目录下
- 首次运行请确保 `resources/` 文件夹在可执行文件同级目录

## 游戏玩法

1. **开始游戏** - 在主菜单选择「开始游戏」进入第一关
2. **战斗** - 使用方向键移动，空格跳跃，鼠标左键攻击，Shift 冲刺闪避
3. **通关条件** - 消灭关卡内所有敌人后，走到关卡尽头的出口
4. **关卡递进** - 完成当前关卡后自动进入下一关
5. **游戏结束** - 当玩家生命值归零时进入游戏结束界面

## 关卡编辑器

游戏内置了功能完整的关卡编辑器：

1. 在主菜单可选择进入编辑模式
2. **放置元素**：支持放置所有类型的敌人和场景装饰物
3. **编辑元素**：选中后可移动、缩放、删除
4. **视图控制**：右键拖动平移视图
5. **保存**：按 Enter 键将关卡保存为 JSON 格式

## 开发说明

- **调试模式**：将 [main.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/SDLFirstGame/main.cpp#L24) 中的 `DEBUG` 宏设为 `true` 可显示碰撞盒和调试信息
- **帧率控制**：游戏以 144 FPS 为目标帧率运行，使用高精度计时器
- **窗口大小**：默认分辨率为 1280×720
- **物理系统**：实现了重力、跳跃、地面检测等简单物理

## 演示视频

- [B站视频演示](https://www.bilibili.com/video/BV1kFYBzkEeU)

## 许可证

本项目仅供学习交流使用。
