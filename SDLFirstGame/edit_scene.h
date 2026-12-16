#pragma once
#include "scene.h"
#include "collision_box.h"
#include "enemy.h"
#include "item.h"
#include "text.h"
#include "level.h"

#include <deque>
#include <string>
#include <utility>
#include <vector>

class EditScene : public Scene {
public:
	EditScene() = default;
	~EditScene() = default;
	void on_enter();
	void on_update(float delta);
	void on_render(Camera& camera);
	void on_input(const SDL_Event& msg);
	void on_exit();
	bool save();

private:
	int edit_level = 2;						// 当前编辑的关卡编号
	const int MIN_LEVEL = 1;
	const int MAX_LEVEL = 4;
	const float GRID_SIZE = 32.0f;			// 网格吸附尺寸
	const size_t MAX_HISTORY = 64;			// 撤销栈上限

	Vector2 mouse_pos;						// 鼠标相对窗口位置
	Vector2 window_pos;						// 窗口位置（摄像机偏移）

	bool is_left_button_down = false;		// 鼠标左键是否按下
	bool is_right_button_down = false;		// 鼠标右键是否按下
	bool is_dragging = false;				// 是否正在拖动选中物体
	bool drag_snapshot_taken = false;		// 本次拖动是否已记录撤销快照
	bool snap_enabled = true;				// 是否开启网格吸附

	// 多选 / 框选
	std::vector<Enemy*> selected_enemies;
	std::vector<Item*> selected_items;
	bool marquee_active = false;
	bool marquee_additive = false;
	Vector2 marquee_start_world;
	Vector2 marquee_end_world;

	// 拖动起始状态
	Vector2 drag_offset;
	Vector2 drag_anchor_initial;
	Enemy* drag_anchor_enemy = nullptr;
	Item* drag_anchor_item = nullptr;
	std::vector<std::pair<Enemy*, Vector2>> drag_enemy_starts;
	std::vector<std::pair<Item*, Vector2>> drag_item_starts;

	// 矩形批量刷
	bool rect_brush_mode = false;
	bool has_brush_item = false;
	std::string brush_item_name;
	nlohmann::json brush_item_template;

	// 复制粘贴
	std::vector<nlohmann::json> clipboard_enemies;
	std::vector<nlohmann::json> clipboard_items;
	int paste_count = 0;

	// 属性面板
	int panel_active_field = 0;

	// 关卡元数据（出生点与摄像机边界）
	bool metadata_mode = false;
	int metadata_active_field = 0;
	Vector2 meta_spawn{ 200.0f, 0.0f };
	LevelBounds meta_bounds;

	std::deque<nlohmann::json> undo_stack;
	std::deque<nlohmann::json> redo_stack;

	std::string status_message;				// 状态栏文字
	float status_timer = 0;					// 状态栏剩余显示时间

	TTF_Font* ui_font = nullptr;
	Text ui_hint;							// 操作提示
	Text ui_hint2;
	Text ui_hint3;
	Text ui_status;
	Text panel_lines[10];

	bool mouse_in_box(CollisionBox* box) const;
	bool point_in_box(CollisionBox* box, const Vector2& world_pos) const;
	Vector2 get_mouse_world() const;
	Vector2 snap_pos(const Vector2& p) const;
	Enemy* primary_enemy() const;
	Item* primary_item() const;
	bool has_selection() const;
	void clear_selection();
	void select_only(Enemy* enemy, Item* item);
	void toggle_selection(Enemy* enemy, Item* item);
	void find_at(const Vector2& world_pos, Enemy*& enemy, Item*& item) const;
	void select_at();
	void select_in_marquee(const Vector2& a, const Vector2& b, bool additive);
	void begin_drag(Enemy* enemy, Item* item);
	void set_panel_text(Text& t, const std::string& s, const Vector2& pos, SDL_Color color);
	void cycle_panel_field(int dir);
	void adjust_selected_property(int dir);
	void record_brush(Item* item);
	void fill_rect_with_brush(const Vector2& a, const Vector2& b);
	void copy_selected();
	void paste_clipboard();
	void apply_metadata_to_level();
	void adjust_metadata(int dir);
	void select_metadata_spawn_from_mouse();
	void load_edit_level(int n);
	nlohmann::json build_level_json() const;
	void apply_level_json(const nlohmann::json& json);
	bool validate_level_json(const nlohmann::json& json, std::string& error) const;
	void push_history();
	void undo();
	void redo();
	void delete_selected();
	void scale_selected(float delta);
	void move_selected(const Vector2& axis);
	void enter_playtest();
	void set_status(const std::string& msg);
};
