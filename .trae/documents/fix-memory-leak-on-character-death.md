# 修复角色死亡导致的内存泄漏

## 问题概述

用户反馈：角色每次死亡时内存会上涨并且不会下降。经代码分析，确认存在内存泄漏，主要集中在 `GameOverScene`（游戏结束场景），每次玩家死亡并进入该场景时都会泄漏资源。

## 当前状态分析

### 死亡流程追踪

1. 玩家死亡（hp <= 0）→ `PlayerDeathState` 启动 0.5s 计时器
2. 计时器触发 → `SceneMgr::switch_to(GameOver)`
   - 调用 `GameOnScene::on_exit()` → `LevelMgr::destory()` 正确释放关卡、敌人、物品
   - 调用 `GameOverScene::on_enter()` ← **泄漏发生处**
3. 玩家选择"继续游戏" → `switch_to(GameOn)`
   - 调用 `GameOverScene::on_exit()` ← **未能正确释放**
   - 调用 `GameOnScene::on_enter()` 重新加载关卡

### 发现的内存泄漏

#### 泄漏点 1（主要）：GameOverScene 字体变量局部遮蔽

文件：[game_over_scene.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/game_over_scene.cpp#L12-L13)

```cpp
void GameOverScene::on_enter() {
    select_game = 0;
    TTF_Font* font_max = TTF_OpenFont("resources/IPix.ttf", 100);  // 局部变量遮蔽成员
    TTF_Font* font = TTF_OpenFont("resources/IPix.ttf", 30);      // 局部变量遮蔽成员
    game_over = Text(u8"游戏结束", font_max, ...);
    ...
}
```

**问题**：`on_enter()` 中使用 `TTF_Font*` 前缀声明了**局部变量** `font` 和 `font_max`，遮蔽了 [game_over_scene.h](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/game_over_scene.h#L24-L25) 中的**同名成员变量**。

**后果**：
- 成员变量 `font`、`font_max` 始终为 `nullptr`
- [on_exit()](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/game_over_scene.cpp#L76-L79) 中 `TTF_CloseFont(font)` 作用于 nullptr 成员（无操作）
- 局部创建的 2 个 TTF_Font 对象每次死亡都被泄漏

#### 泄漏点 2（主要）：GameOverScene Text 贴图未释放

文件：[game_over_scene.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/game_over_scene.cpp#L14-L17)

```cpp
game_over = Text(u8"游戏结束", font_max, { ... });
resume   = Text(u8"继续游戏", font, { ... });
menu     = Text(u8"游戏菜单", font, { ... });
exit_game= Text(u8"退出游戏", font, { ... });
```

**问题**：使用 `=` 赋值运算符（默认拷贝赋值）而非 `Text::set()` 方法给成员 Text 对象赋值。

参考 [text.h](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/text.h#L30-L44)：`set()` 方法会调用 `SDL_DestroyTexture(texture)` 释放旧贴图，而默认 `=` 赋值运算符**不会**释放旧贴图。

**后果**：
- 第 2 次及以后死亡时，`game_over`/`resume`/`menu`/`exit_game` 成员已在首次渲染时创建了 SDL_Texture
- 重新赋值时旧 texture 指针被覆盖为 nullptr（临时对象 texture 为 nullptr），导致旧贴图泄漏
- 每次死亡泄漏最多 4 个 SDL_Texture

#### 泄漏点 3（次要，非每次死亡）：main.cpp 中 Camera 未释放

文件：[main.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/main.cpp#L63)

```cpp
Camera* camera = new Camera(renderer);
// 程序结束时未 delete camera
```

**问题**：`camera` 在程序结束时未 delete。此为单次泄漏（程序启动时），非每次死亡触发，但应一并修复。

## 修改方案

### 修改 1：修复 game_over_scene.cpp 字体泄漏

**文件**：`丧尸突围/game_over_scene.cpp`

**做法**：将 `on_enter()` 中创建字体的语句去掉 `TTF_Font*` 前缀，改为赋值给成员变量（与 [menu_scene.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/menu_scene.cpp#L14) 和 [instruction_scene.cpp](file:///d:/2025游戏策划/GameCode/FirstSDLGame/丧尸突围/instruction_scene.cpp#L11-L13) 的正确写法保持一致）。

```cpp
void GameOverScene::on_enter() {
    select_game = 0;

    font_max = TTF_OpenFont("resources/IPix.ttf", 100);
    font = TTF_OpenFont("resources/IPix.ttf", 30);
    ...
}
```

并在 `on_exit()` 中将成员置空以避免悬垂指针：

```cpp
void GameOverScene::on_exit() {
    TTF_CloseFont(font);
    TTF_CloseFont(font_max);
    font = nullptr;
    font_max = nullptr;
}
```

### 修改 2：修复 game_over_scene.cpp Text 贴图泄漏

**文件**：`丧尸突围/game_over_scene.cpp`

**做法**：将 `on_enter()` 中对 4 个 Text 成员的赋值从 `=` 运算符改为调用 `set()` 方法，确保旧 texture 被释放。

```cpp
game_over.set(u8"游戏结束", font_max, { window_size.x / 2, window_size.y / 10 * 3 });
resume.set(u8"继续游戏", font, { window_size.x / 2, window_size.y / 10 * 5 });
menu.set(u8"游戏菜单", font, { window_size.x / 2, window_size.y / 10 * 6 });
exit_game.set(u8"退出游戏", font, { window_size.x / 2, window_size.y / 10 * 7 });
```

### 修改 3：修复 main.cpp Camera 泄漏

**文件**：`丧尸突围/main.cpp`

**做法**：在程序退出前（`SDL_DestroyRenderer` 之前）释放 camera。

```cpp
// 释放资源
delete camera;
SDL_DestroyRenderer(renderer);
SDL_DestroyWindow(window);
```

## 假设与决策

1. **不修改 Animation 类的析构函数**：`Animation::~Animation() = default` 不释放 SDL_Texture，这是有意为之——texture 由 `ResMgr` 统一持有并被多个 Animation 实例共享。Character 析构时仅删除 Animation 对象本身，不释放共享 texture，行为正确。

2. **不修改 ResMgr 析构**：`ResMgr` 作为单例存活到程序结束，其动画/音频资源在程序退出时统一由 OS 回收。这是单次泄漏，非每次死亡触发，不在本次修复范围。

3. **不修改 Level 析构**：`Level::~Level()` 仅 `clear()` 列表不 `delete` 指针，但敌人/物品的所有权在 `LevelMgr`（`LevelMgr::destory()` 负责释放），Level 的列表只是副本。当前行为正确，无需修改。

4. **修复范围限定**：仅修复"每次死亡导致内存上涨"的直接原因（GameOverScene 的字体与贴图泄漏），外加 main.cpp 的 Camera 泄漏。不引入额外重构。

## 验证步骤

1. 编译项目确认无编译错误
2. 运行游戏，让玩家角色死亡多次（至少 3 次），观察任务管理器中进程内存：
   - 修复前：每次死亡后内存持续上涨且不回落
   - 修复后：每次死亡后内存应基本稳定（允许小幅波动）
3. 在 GameOver 界面选择"继续游戏"正常返回游戏，确认流程无回归
4. 在 GameOver 界面选择"游戏菜单"/"退出游戏"确认功能正常
