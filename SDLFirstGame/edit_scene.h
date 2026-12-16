#pragma once
#include "scene.h"
#include "collision_box.h"
#include "enemy.h"
#include "item.h"
#include "text.h"

#include <deque>
#include <string>

class EditScene : public Scene {
public:
	EditScene() = default;
	~EditScene() = default;
	void on_enter();
	void on_update(float delta);
	void on_render(Camera& camera);
	void on_input(const SDL_Event& msg);
	void on_exit();
	void save();

private:
	int edit_level = 2;						// 当前编辑的关卡编号
	const int MIN_LEVEL = 1;
	const int MAX_LEVEL = 2;
	const float GRID_SIZE = 32.0f;			// 网格吸附尺寸
	const size_t MAX_HISTORY = 64;			// 撤销栈上限

	Vector2 mouse_pos;						// 鼠标相对窗口位置
	Vector2 window_pos;						// 窗口位置（摄像机偏移）
	Vector2 drag_offset;					// 拖动时鼠标到物体的偏移

	bool is_left_button_down = false;		// 鼠标左键是否按下
	bool is_right_button_down = false;		// 鼠标右键是否按下
	bool is_dragging = false;				// 是否正在拖动选中物体
	bool drag_snapshot_taken = false;		// 本次拖动是否已记录撤销快照
	bool snap_enabled = true;				// 是否开启网格吸附

	Enemy* selected_enemy = nullptr;		// 选中的敌人
	Item* selected_item = nullptr;			// 选中的物品

	std::deque<nlohmann::json> undo_stack;
	std::deque<nlohmann::json> redo_stack;

	std::string status_message;				// 状态栏文字
	float status_timer = 0;					// 状态栏剩余显示时间

	TTF_Font* ui_font = nullptr;
	Text ui_hint;							// 操作提示第一行
	Text ui_hint2;							// 操作提示第二行
	Text ui_status;							// 状态提示

	bool mouse_in_box(CollisionBox* box);
	Vector2 get_mouse_world() const;
	Vector2 snap_pos(const Vector2& p) const;
	void clear_selection();
	void select_at();
	void load_edit_level(int n);
	nlohmann::json build_level_json() const;
	void apply_level_json(const nlohmann::json& json);
	void push_history();
	void undo();
	void redo();
	void delete_selected();
	void scale_selected(float delta);
	void enter_playtest();
	void set_status(const std::string& msg);
};
