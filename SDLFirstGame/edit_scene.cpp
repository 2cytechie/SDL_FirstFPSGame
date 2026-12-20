#include "edit_scene.h"
#include "level_mgr.h"
#include "scene_mgr.h"
#include "game_on_scene.h"
#include "player_ins.h"
#include "enemy_ins.h"
#include "item_ins.h"
#include "res_mgr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

extern const bool DEBUG;

namespace {
	// 1280x720 Godot 风格编辑器布局
	const float LEFT_W = 216.0f;
	const float RIGHT_W = 220.0f;
	const float TOP_H = 60.0f;
	const float BOTTOM_H = 102.0f;
	const float STATUS_H = 22.0f;
	const float VIEW_X = LEFT_W;
	const float VIEW_Y = TOP_H;
	const float VIEW_W = 1280.0f - LEFT_W - RIGHT_W;
	const float VIEW_H = 720.0f - TOP_H - BOTTOM_H - STATUS_H;
	const float BOTTOM_Y = TOP_H + VIEW_H;
	const float STATUS_Y = 720.0f - STATUS_H;
	const float TREE_HEADER_Y = 60.0f;
	const float TREE_LIST_Y = 92.0f;
	const int TREE_ROW_H = 20;
	const int TREE_VISIBLE_ROWS = 25;
	const float INSPECTOR_X = 1060.0f;
	const float INSPECTOR_FIELD_START_Y = 142.0f;
	const float INSPECTOR_ROW_H = 24.0f;

	const SDL_Color C_TOPBAR{ 34, 36, 42, 255 };
	const SDL_Color C_TOOLBAR{ 46, 49, 56, 255 };
	const SDL_Color C_PANEL{ 40, 42, 48, 255 };
	const SDL_Color C_PANEL_HEADER{ 32, 34, 40, 255 };
	const SDL_Color C_PANEL_DARK{ 29, 31, 36, 255 };
	const SDL_Color C_BORDER{ 18, 19, 23, 255 };
	const SDL_Color C_VIEW_BG{ 27, 30, 36, 255 };
	const SDL_Color C_TEXT{ 226, 230, 238, 255 };
	const SDL_Color C_TEXT_DIM{ 150, 156, 168, 255 };
	const SDL_Color C_ACCENT{ 74, 130, 200, 255 };
	const SDL_Color C_ACCENT_DARK{ 48, 85, 132, 255 };
	const SDL_Color C_WARN{ 255, 196, 110, 255 };
	const SDL_Color C_OK{ 130, 210, 150, 255 };
	const SDL_Color C_RED{ 224, 92, 92, 255 };

	enum ToolbarAction {
		TB_SAVE = 0, TB_UNDO, TB_REDO, TB_SNAP, TB_GRID,
		TB_ZOOM_OUT, TB_ZOOM_RESET, TB_ZOOM_IN, TB_CENTER,
		TB_RECT_BRUSH, TB_METADATA, TB_PLAYTEST, TB_SWITCH_LEVEL, TB_RELOAD
	};

	struct ToolbarItem {
		int action;
		const char* label;
		int width;
	};

	const ToolbarItem TOOLBAR_ITEMS[] = {
		{ TB_SAVE, u8"保存", 58 },
		{ TB_UNDO, u8"撤销", 58 },
		{ TB_REDO, u8"重做", 58 },
		{ TB_SNAP, u8"吸附", 58 },
		{ TB_GRID, u8"网格", 58 },
		{ TB_ZOOM_OUT, u8"缩小", 58 },
		{ TB_ZOOM_RESET, u8"100%", 60 },
		{ TB_ZOOM_IN, u8"放大", 58 },
		{ TB_CENTER, u8"居中", 58 },
		{ TB_RECT_BRUSH, u8"矩形刷", 74 },
		{ TB_METADATA, u8"元数据", 74 },
		{ TB_PLAYTEST, u8"试玩", 58 },
		{ TB_SWITCH_LEVEL, u8"切关", 58 },
		{ TB_RELOAD, u8"重载", 58 }
	};
	const int TOOLBAR_ITEM_COUNT = (int)(sizeof(TOOLBAR_ITEMS) / sizeof(TOOLBAR_ITEMS[0]));

	SDL_Rect toolbar_rect(int index) {
		int x = 8;
		for (int i = 0; i < index && i < TOOLBAR_ITEM_COUNT; i++) {
			x += TOOLBAR_ITEMS[i].width + 6;
		}
		return SDL_Rect{ x, 32, TOOLBAR_ITEMS[index].width, 24 };
	}

	SDL_Rect top_menu_rect(int index) {
		return SDL_Rect{ 8 + index * 46, 0, 44, 28 };
	}

	SDL_Rect top_play_rect() { return SDL_Rect{ 1128, 3, 36, 22 }; }
	SDL_Rect top_pause_rect() { return SDL_Rect{ 1168, 3, 36, 22 }; }
	SDL_Rect top_stop_rect() { return SDL_Rect{ 1208, 3, 36, 22 }; }
	SDL_Rect top_scene_tab_rect() { return SDL_Rect{ 596, 2, 162, 24 }; }
	SDL_Rect top_workspace_rect() { return SDL_Rect{ 552, 4, 38, 20 }; }
	SDL_Rect bottom_tab0_rect() { return SDL_Rect{ 0, (int)BOTTOM_Y, 64, 22 }; }
	SDL_Rect bottom_tab1_rect() { return SDL_Rect{ 64, (int)BOTTOM_Y, 88, 22 }; }

	bool point_in_rect(float x, float y, const SDL_Rect& r) {
		return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
	}

	void set_draw_color(SDL_Renderer* r, SDL_Color c) {
		SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
	}

	void draw_line(SDL_Renderer* r, int x1, int y1, int x2, int y2, SDL_Color c) {
		set_draw_color(r, c);
		SDL_RenderDrawLine(r, x1, y1, x2, y2);
	}

	void draw_fill(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c) {
		set_draw_color(r, c);
		SDL_Rect rect{ x, y, w, h };
		SDL_RenderFillRect(r, &rect);
	}

	void draw_frame(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c) {
		set_draw_color(r, c);
		SDL_Rect rect{ x, y, w, h };
		SDL_RenderDrawRect(r, &rect);
	}

	void fill_triangle_right(SDL_Renderer* r, int x, int y, int width, int height, SDL_Color c) {
		set_draw_color(r, c);
		int half = height / 2;
		for (int dy = -half; dy <= half; dy++) {
			float ratio = 1.0f - (float)std::abs(dy) / (float)std::max(1, half);
			int len = (int)(width * ratio);
			SDL_RenderDrawLine(r, x, y + half + dy, x + len, y + half + dy);
		}
	}

	void fill_triangle_down(SDL_Renderer* r, int x, int y, int size, SDL_Color c) {
		set_draw_color(r, c);
		for (int i = 0; i < size; i++) {
			int half = (size - i) / 2;
			SDL_RenderDrawLine(r, x + size / 2 - half, y + i, x + size / 2 + half, y + i);
		}
	}

	void draw_diamond(SDL_Renderer* r, int cx, int cy, int rad, SDL_Color c) {
		set_draw_color(r, c);
		for (int i = -rad; i <= rad; i++) {
			int half = rad - std::abs(i);
			SDL_RenderDrawLine(r, cx - half, cy + i, cx + half, cy + i);
		}
	}

	void draw_grid_icon(SDL_Renderer* r, int x, int y, int size, SDL_Color c) {
		set_draw_color(r, c);
		SDL_Rect rc{ x, y, size, size };
		SDL_RenderDrawRect(r, &rc);
		for (int i = 1; i < 3; i++) {
			int p = x + size * i / 3;
			SDL_RenderDrawLine(r, p, y, p, y + size);
			p = y + size * i / 3;
			SDL_RenderDrawLine(r, x, p, x + size, p);
		}
	}

	void draw_floppy_icon(SDL_Renderer* r, int x, int y, SDL_Color c) {
		draw_frame(r, x, y, 12, 12, c);
		draw_fill(r, x + 3, y + 1, 5, 4, c);
		draw_fill(r, x + 2, y + 7, 8, 4, c);
		draw_fill(r, x + 3, y + 8, 6, 2, SDL_Color{ 46, 49, 56, 255 });
	}

	void draw_magnifier_icon(SDL_Renderer* r, int x, int y, int dir, SDL_Color c) {
		set_draw_color(r, c);
		for (int a = 0; a < 360; a += 8) {
			float rad = a * 3.1415926f / 180.0f;
			int px = x + 5 + (int)(4 * std::cos(rad));
			int py = y + 5 + (int)(4 * std::sin(rad));
			SDL_RenderDrawPoint(r, px, py);
		}
		draw_line(r, x + 8, y + 8, x + 12, y + 12, c);
		draw_line(r, x + 5 + dir * 2, y + 5, x + 5 - dir * 2, y + 5, c);
		if (dir > 0) draw_line(r, x + 5, y + 5 - 2, x + 5, y + 5 + 2, c);
	}

	void draw_arrow_icon(SDL_Renderer* r, int x, int y, bool redo, SDL_Color c) {
		set_draw_color(r, c);
		if (!redo) {
			draw_line(r, x + 10, y + 3, x + 4, y + 3, c);
			draw_line(r, x + 4, y + 3, x + 4, y + 9, c);
			draw_line(r, x + 4, y + 3, x + 7, y + 6, c);
			draw_line(r, x + 4, y + 3, x + 7, y, c);
		}
		else {
			draw_line(r, x + 2, y + 3, x + 8, y + 3, c);
			draw_line(r, x + 8, y + 3, x + 8, y + 9, c);
			draw_line(r, x + 8, y + 3, x + 5, y + 6, c);
			draw_line(r, x + 8, y + 3, x + 5, y, c);
		}
	}
}

bool EditScene::mouse_in_box(CollisionBox* box) const {
	return point_in_box(box, get_mouse_world());
}

bool EditScene::point_in_box(CollisionBox* box, const Vector2& world_pos) const {
	if (!box) return false;
	Vector2 box_pos = box->get_pos();
	Vector2 box_size = box->get_size();
	return world_pos.x >= box_pos.x - box_size.x / 2 && world_pos.x <= box_pos.x + box_size.x / 2 &&
		world_pos.y >= box_pos.y - box_size.y / 2 && world_pos.y <= box_pos.y + box_size.y / 2;
}

SDL_Rect EditScene::viewport_rect() const {
	return SDL_Rect{ (int)VIEW_X, (int)VIEW_Y, (int)VIEW_W, (int)VIEW_H };
}

bool EditScene::mouse_in_viewport() const {
	return mouse_pos.x >= VIEW_X && mouse_pos.x < VIEW_X + VIEW_W &&
		mouse_pos.y >= VIEW_Y && mouse_pos.y < VIEW_Y + VIEW_H;
}

Vector2 EditScene::get_mouse_world() const {
	float lx = (mouse_pos.x - VIEW_X) / view_zoom;
	float ly = (mouse_pos.y - VIEW_Y) / view_zoom;
	return Vector2(window_pos.x + lx, window_pos.y + ly);
}

Vector2 EditScene::world_to_screen(const Vector2& world) const {
	return Vector2(
		VIEW_X + (world.x - window_pos.x) * view_zoom,
		VIEW_Y + (world.y - window_pos.y) * view_zoom
	);
}

void EditScene::zoom_view(float factor, const Vector2& screen_pivot) {
	float old_zoom = view_zoom;
	Vector2 pivot{ screen_pivot.x, screen_pivot.y };
	if (pivot.x < VIEW_X || pivot.x > VIEW_X + VIEW_W || pivot.y < VIEW_Y || pivot.y > VIEW_Y + VIEW_H) {
		pivot = Vector2(VIEW_X + VIEW_W / 2.0f, VIEW_Y + VIEW_H / 2.0f);
	}
	// 让光标下的世界坐标在缩放前后保持不变
	float lx = (pivot.x - VIEW_X) / old_zoom;
	float ly = (pivot.y - VIEW_Y) / old_zoom;
	Vector2 world_before{ window_pos.x + lx, window_pos.y + ly };
	float new_zoom = std::max(0.25f, std::min(4.0f, old_zoom * factor));
	view_zoom = new_zoom;
	window_pos = Vector2(
		world_before.x - (pivot.x - VIEW_X) / new_zoom,
		world_before.y - (pivot.y - VIEW_Y) / new_zoom
	);
}

void EditScene::center_view_on(const Vector2& world_pos) {
	window_pos = Vector2(
		world_pos.x - (VIEW_W / 2.0f) / view_zoom,
		world_pos.y - (VIEW_H / 2.0f) / view_zoom
	);
}

void EditScene::append_log(const std::string& msg) {
	if (msg.empty()) return;
	log_lines.push_back(msg);
	if (log_lines.size() > 20) {
		log_lines.erase(log_lines.begin(), log_lines.begin() + (long)(log_lines.size() - 20));
	}
}

void EditScene::rebuild_tree_rows() {
	tree_rows.clear();
	TreeRow root;
	root.kind = 0;
	root.label = "level" + std::to_string(edit_level) + ".json";
	root.depth = 0;
	tree_rows.push_back(root);

	auto enemies = LevelMgr::instance()->get_enemy_list();
	TreeRow enemy_cat;
	enemy_cat.kind = 1;
	enemy_cat.label = "Enemies (" + std::to_string(enemies.size()) + ")";
	enemy_cat.depth = 1;
	enemy_cat.count = (int)enemies.size();
	tree_rows.push_back(enemy_cat);
	if (enemies_expanded) {
		for (size_t i = 0; i < enemies.size(); i++) {
			if (!enemies[i]) continue;
			TreeRow row;
			row.kind = 2;
			row.enemy = enemies[i];
			row.label = enemies[i]->get_name() + " #" + std::to_string(i + 1);
			row.depth = 2;
			tree_rows.push_back(row);
		}
	}

	auto items = LevelMgr::instance()->get_item_list();
	TreeRow item_cat;
	item_cat.kind = 1;
	item_cat.label = "Items (" + std::to_string(items.size()) + ")";
	item_cat.depth = 1;
	item_cat.count = (int)items.size();
	tree_rows.push_back(item_cat);
	if (items_expanded) {
		for (size_t i = 0; i < items.size(); i++) {
			if (!items[i]) continue;
			TreeRow row;
			row.kind = 3;
			row.item = items[i];
			row.label = items[i]->get_name() + " #" + std::to_string(i + 1);
			row.depth = 2;
			tree_rows.push_back(row);
		}
	}
	int max_scroll = std::max(0, (int)tree_rows.size() - TREE_VISIBLE_ROWS);
	scene_tree_scroll = std::max(0, std::min(scene_tree_scroll, max_scroll));
}

void EditScene::scroll_tree_to_selected() {
	if (tree_rows.empty()) return;
	Enemy* target_enemy = primary_enemy();
	Item* target_item = primary_item();
	if (!target_enemy && !target_item) return;
	for (int i = 0; i < (int)tree_rows.size(); i++) {
		if ((target_enemy && tree_rows[i].enemy == target_enemy) ||
			(target_item && tree_rows[i].item == target_item)) {
			if (i < scene_tree_scroll) scene_tree_scroll = i;
			else if (i >= scene_tree_scroll + TREE_VISIBLE_ROWS) scene_tree_scroll = i - TREE_VISIBLE_ROWS + 1;
			scene_tree_scroll = std::max(0, scene_tree_scroll);
			return;
		}
	}
}

void EditScene::draw_cached_text(Camera& camera, int slot, const std::string& s, const Vector2& pos,
	SDL_Color color, Text::TextType type) {
	if (slot < 0 || slot >= 128 || !ui_font) return;
	Text& t = ui_pool[slot];
	if (t.text != s || t.font != ui_font || t.type != type ||
		t.color.r != color.r || t.color.g != color.g || t.color.b != color.b || t.color.a != color.a) {
		t.set(s, ui_font, pos, type, color);
	}
	else {
		t.position = pos;
	}
	camera.draw_text(&t);
}

Vector2 EditScene::snap_pos(const Vector2& p) const {
	return Vector2(
		std::round(p.x / GRID_SIZE) * GRID_SIZE,
		std::round(p.y / GRID_SIZE) * GRID_SIZE
	);
}

Enemy* EditScene::primary_enemy() const {
	return selected_enemies.empty() ? nullptr : selected_enemies.back();
}

Item* EditScene::primary_item() const {
	return selected_items.empty() ? nullptr : selected_items.back();
}

bool EditScene::has_selection() const {
	return !selected_enemies.empty() || !selected_items.empty();
}

void EditScene::clear_selection() {
	selected_enemies.clear();
	selected_items.clear();
	is_dragging = false;
	drag_snapshot_taken = false;
	drag_anchor_enemy = nullptr;
	drag_anchor_item = nullptr;
	drag_enemy_starts.clear();
	drag_item_starts.clear();
}

void EditScene::select_only(Enemy* enemy, Item* item) {
	selected_enemies.clear();
	selected_items.clear();
	if (enemy) selected_enemies.push_back(enemy);
	if (item) selected_items.push_back(item);
	panel_active_field = 0;
	scroll_tree_to_selected();
}

void EditScene::toggle_selection(Enemy* enemy, Item* item) {
	if (enemy) {
		auto it = std::find(selected_enemies.begin(), selected_enemies.end(), enemy);
		if (it != selected_enemies.end()) selected_enemies.erase(it);
		else {
			selected_enemies.push_back(enemy);
			panel_active_field = 0;
		}
	}
	if (item) {
		auto it = std::find(selected_items.begin(), selected_items.end(), item);
		if (it != selected_items.end()) selected_items.erase(it);
		else {
			selected_items.push_back(item);
			panel_active_field = 0;
		}
	}
}

void EditScene::find_at(const Vector2& world_pos, Enemy*& enemy, Item*& item) const {
	enemy = nullptr;
	item = nullptr;
	auto enemies = LevelMgr::instance()->get_enemy_list();
	for (auto it = enemies.rbegin(); it != enemies.rend(); ++it) {
		if (*it && point_in_box((*it)->get_block_box(), world_pos)) {
			enemy = *it;
			return;
		}
	}
	auto items = LevelMgr::instance()->get_item_list();
	for (auto it = items.rbegin(); it != items.rend(); ++it) {
		if (*it && point_in_box((*it)->get_block_box(), world_pos)) {
			item = *it;
			return;
		}
	}
}

void EditScene::select_at() {
	Enemy* enemy = nullptr;
	Item* item = nullptr;
	find_at(get_mouse_world(), enemy, item);
	clear_selection();
	if (enemy) selected_enemies.push_back(enemy);
	if (item) selected_items.push_back(item);
	panel_active_field = 0;
	scroll_tree_to_selected();
}

void EditScene::select_in_marquee(const Vector2& a, const Vector2& b, bool additive) {
	float min_x = std::min(a.x, b.x);
	float max_x = std::max(a.x, b.x);
	float min_y = std::min(a.y, b.y);
	float max_y = std::max(a.y, b.y);
	if (!additive) {
		selected_enemies.clear();
		selected_items.clear();
	}
	auto overlaps = [&](CollisionBox* box) {
		if (!box) return false;
		Vector2 p = box->get_pos();
		Vector2 s = box->get_size();
		float left = p.x - s.x / 2, right = p.x + s.x / 2;
		float top = p.y - s.y / 2, bottom = p.y + s.y / 2;
		return right >= min_x && left <= max_x && bottom >= min_y && top <= max_y;
	};
	for (Enemy* enemy : LevelMgr::instance()->get_enemy_list()) {
		if (!enemy || !overlaps(enemy->get_block_box())) continue;
		if (std::find(selected_enemies.begin(), selected_enemies.end(), enemy) == selected_enemies.end()) {
			selected_enemies.push_back(enemy);
		}
	}
	for (Item* item : LevelMgr::instance()->get_item_list()) {
		if (!item || !overlaps(item->get_block_box())) continue;
		if (std::find(selected_items.begin(), selected_items.end(), item) == selected_items.end()) {
			selected_items.push_back(item);
		}
	}
	panel_active_field = 0;
	scroll_tree_to_selected();
}

void EditScene::begin_drag(Enemy* enemy, Item* item) {
	if (!enemy && !item) return;
	drag_anchor_enemy = enemy;
	drag_anchor_item = item;
	drag_anchor_initial = enemy ? enemy->get_pos() : item->get_pos();
	drag_offset = get_mouse_world() - drag_anchor_initial;
	drag_enemy_starts.clear();
	drag_item_starts.clear();
	for (Enemy* e : selected_enemies) {
		if (e) drag_enemy_starts.push_back({ e, e->get_pos() });
	}
	for (Item* i : selected_items) {
		if (i) drag_item_starts.push_back({ i, i->get_pos() });
	}
	is_dragging = true;
	drag_snapshot_taken = false;
}

void EditScene::set_status(const std::string& msg) {
	status_message = msg;
	status_timer = 2.5f;
	append_log(msg);
}

void EditScene::set_panel_text(Text& t, const std::string& s, const Vector2& pos, SDL_Color color) {
	if (t.text != s || t.font != ui_font || t.color.r != color.r || t.color.g != color.g || t.color.b != color.b) {
		t.set(s, ui_font, pos, Text::TextType::Left, color);
	}
	else {
		t.position = pos;
	}
}

void EditScene::on_enter() {
	// 每次进入都重置视图与编辑状态
	window_pos = Vector2(0, 0);
	mouse_pos = Vector2(0, 0);
	view_zoom = 1.0f;
	grid_visible = true;
	is_left_button_down = false;
	is_right_button_down = false;
	is_middle_button_down = false;
	is_panning = false;
	marquee_active = false;
	rect_brush_mode = false;
	metadata_mode = false;
	enemies_expanded = true;
	items_expanded = true;
	scene_tree_scroll = 0;
	bottom_tab = 0;
	log_lines.clear();
	clear_selection();
	undo_stack.clear();
	redo_stack.clear();
	status_message.clear();
	status_timer = 0;
	panel_active_field = 0;
	metadata_active_field = 0;

	if (!ui_font) {
		ui_font = TTF_OpenFont("resources/IPix.ttf", 15);
	}

	// 编辑模式统一使用一个默认角色，并关闭重力
	LevelMgr::instance()->select_player(1);
	load_edit_level(edit_level);
	append_log(u8"Godot 风格编辑器已就绪：中键/右键平移，滚轮缩放，F5 试玩");
}

void EditScene::load_edit_level(int n) {
	LevelMgr::instance()->load_level(n);

	if (Player* player = LevelMgr::instance()->get_player()) {
		player->set_gravity_enabled(false);
		player->set_velocity(Vector2(0, 0));
	}
	// 编辑模式关闭所有敌人的重力，防止加载后下落
	for (Enemy* enemy : LevelMgr::instance()->get_enemy_list()) {
		if (!enemy) continue;
		enemy->set_gravity_enabled(false);
		enemy->set_velocity(Vector2(0, 0));
		enemy->set_pos(enemy->get_revive_pos());
	}
	meta_spawn = LevelMgr::instance()->get_spawn_point();
	meta_bounds = LevelMgr::instance()->get_level_bounds();
	clear_selection();
	marquee_active = false;
	is_panning = false;
	is_right_button_down = false;
	is_middle_button_down = false;
	scene_tree_scroll = 0;
	enemies_expanded = true;
	items_expanded = true;
	center_view_on(meta_spawn);
	rebuild_tree_rows();
	append_log(u8"已打开 level" + std::to_string(n));
}

void EditScene::on_exit() {
	LevelMgr::instance()->destory();
	clear_selection();
	undo_stack.clear();
	redo_stack.clear();
	clipboard_enemies.clear();
	clipboard_items.clear();
	marquee_active = false;
	rect_brush_mode = false;
	metadata_mode = false;
	is_panning = false;
	tree_rows.clear();
	if (ui_font) {
		TTF_CloseFont(ui_font);
		ui_font = nullptr;
	}
}

void EditScene::on_update(float delta) {
	if (status_timer > 0) {
		status_timer -= delta;
		if (status_timer < 0) status_timer = 0;
	}
	rebuild_tree_rows();
	LevelMgr::instance()->on_update(delta);
}

void EditScene::on_render(Camera& camera) {
	SDL_Renderer* r = camera.renderer;
	SDL_RenderSetViewport(r, nullptr);
	SDL_RenderSetScale(r, 1.0f, 1.0f);
	camera.set_pos(Vector2(0, 0));
	camera.window_size = Vector2(1280.0f, 720.0f);

	// ===== 中央视口：世界按 view_zoom / window_pos 平移缩放后裁剪在视口矩形内 =====
	SDL_Rect vp = viewport_rect();
	SDL_RenderSetViewport(r, &vp);
	SDL_RenderSetScale(r, view_zoom, view_zoom);
	camera.set_pos(window_pos);
	camera.window_size = Vector2(VIEW_W / view_zoom, VIEW_H / view_zoom);

	SDL_Rect world_bg{
		(int)std::floor(window_pos.x) - 4,
		(int)std::floor(window_pos.y) - 4,
		(int)std::ceil(VIEW_W / view_zoom) + 8,
		(int)std::ceil(VIEW_H / view_zoom) + 8
	};
	camera.fill_rect(&world_bg, C_VIEW_BG);

	float view_left = window_pos.x;
	float view_top = window_pos.y;
	float view_right = view_left + VIEW_W / view_zoom;
	float view_bottom = view_top + VIEW_H / view_zoom;

	// 网格与原点坐标轴
	if (grid_visible) {
		float start_x = std::floor(view_left / GRID_SIZE) * GRID_SIZE;
		float start_y = std::floor(view_top / GRID_SIZE) * GRID_SIZE;
		int line_w = std::max(1, (int)std::lround(1.0f / view_zoom));
		for (float x = start_x; x <= view_right; x += GRID_SIZE) {
			bool major = (int)std::llround(x / GRID_SIZE) % 4 == 0;
			SDL_Color col = major ? SDL_Color{ 255, 255, 255, 38 } : SDL_Color{ 255, 255, 255, 18 };
			SDL_Rect line{ (int)std::lround(x), (int)std::lround(view_top), line_w, (int)std::ceil(view_bottom - view_top) + 2 };
			camera.fill_rect(&line, col);
		}
		for (float y = start_y; y <= view_bottom; y += GRID_SIZE) {
			bool major = (int)std::llround(y / GRID_SIZE) % 4 == 0;
			SDL_Color col = major ? SDL_Color{ 255, 255, 255, 38 } : SDL_Color{ 255, 255, 255, 18 };
			SDL_Rect line{ (int)std::lround(view_left), (int)std::lround(y), (int)std::ceil(view_right - view_left) + 2, line_w };
			camera.fill_rect(&line, col);
		}
	}
	if (view_left <= 0.0f && view_right >= 0.0f) {
		SDL_Rect axis_x{ 0, (int)std::lround(view_top), std::max(1, (int)std::lround(1.0f / view_zoom)), (int)std::ceil(view_bottom - view_top) + 2 };
		camera.fill_rect(&axis_x, SDL_Color{ 220, 70, 70, 180 });
	}
	if (view_top <= 0.0f && view_bottom >= 0.0f) {
		SDL_Rect axis_y{ (int)std::lround(view_left), 0, (int)std::ceil(view_right - view_left) + 2, std::max(1, (int)std::lround(1.0f / view_zoom)) };
		camera.fill_rect(&axis_y, SDL_Color{ 80, 200, 100, 180 });
	}

	// 元数据边界与出生点标记
	if (metadata_mode) {
		SDL_Rect bounds_rect{
			(int)meta_bounds.min_x,
			(int)meta_bounds.min_y,
			(int)(meta_bounds.max_x - meta_bounds.min_x),
			(int)(meta_bounds.max_y - meta_bounds.min_y)
		};
		camera.draw_rect(&bounds_rect, SDL_Color{ 190, 110, 240, 255 });
	}
	{
		SDL_Rect spawn_rect{ (int)meta_spawn.x - 14, (int)meta_spawn.y - 26, 28, 28 };
		camera.draw_rect(&spawn_rect, SDL_Color{ 90, 220, 130, 200 });
	}

	LevelMgr::instance()->on_render(camera);

	// 选中对象高亮框
	for (Enemy* e : selected_enemies) {
		if (!e || !e->get_block_box()) continue;
		Vector2 p = e->get_block_box()->get_pos();
		Vector2 s = e->get_block_box()->get_size();
		SDL_Rect rc{ (int)std::lround(p.x - s.x / 2), (int)std::lround(p.y - s.y / 2), (int)std::lround(s.x), (int)std::lround(s.y) };
		camera.draw_rect(&rc, SDL_Color{ 255, 180, 80, 255 });
	}
	for (Item* it : selected_items) {
		if (!it || !it->get_block_box()) continue;
		Vector2 p = it->get_block_box()->get_pos();
		Vector2 s = it->get_block_box()->get_size();
		SDL_Rect rc{ (int)std::lround(p.x - s.x / 2), (int)std::lround(p.y - s.y / 2), (int)std::lround(s.x), (int)std::lround(s.y) };
		camera.draw_rect(&rc, SDL_Color{ 90, 210, 240, 255 });
	}

	// 框选 / 矩形批量刷预览框
	if (marquee_active) {
		float min_x = std::min(marquee_start_world.x, marquee_end_world.x);
		float max_x = std::max(marquee_start_world.x, marquee_end_world.x);
		float min_y = std::min(marquee_start_world.y, marquee_end_world.y);
		float max_y = std::max(marquee_start_world.y, marquee_end_world.y);
		SDL_Rect box{ (int)min_x, (int)min_y, (int)(max_x - min_x), (int)(max_y - min_y) };
		SDL_Color color = rect_brush_mode ? SDL_Color{ 255, 160, 60, 255 } : SDL_Color{ 100, 160, 255, 255 };
		SDL_Rect fill_rect = box;
		SDL_Color fill = color;
		fill.a = 45;
		camera.fill_rect(&fill_rect, fill);
		camera.draw_rect(&box, color);
	}

	if (DEBUG) {
		CollisionMgr::instance()->on_debug_render(camera);
	}

	// 恢复默认渲染状态，绘制编辑器面板
	SDL_RenderSetViewport(r, nullptr);
	SDL_RenderSetScale(r, 1.0f, 1.0f);
	camera.set_pos(Vector2(0, 0));
	camera.window_size = Vector2(1280.0f, 720.0f);

	render_top_bar(camera);
	render_toolbar(camera);
	render_scene_tree(camera);
	render_inspector(camera);
	render_bottom_panel(camera);
	render_status_bar(camera);
}

void EditScene::render_top_bar(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, 0, 0, 1280, 28, C_TOPBAR);
	draw_fill(r, 0, 27, 1280, 1, C_BORDER);

	const char* menus[] = { u8"文件", u8"编辑", u8"视图", u8"关卡", u8"帮助" };
	for (int i = 0; i < 5; i++) {
		SDL_Rect rc = top_menu_rect(i);
		if (point_in_rect(mouse_pos.x, mouse_pos.y, rc)) {
			draw_fill(r, rc.x, rc.y, rc.w, rc.h, SDL_Color{ 58, 62, 72, 255 });
		}
		draw_cached_text(camera, i, menus[i], Vector2((float)rc.x + 8, 14), C_TEXT);
	}

	SDL_Rect ws = top_workspace_rect();
	draw_fill(r, ws.x, ws.y, ws.w, ws.h, C_ACCENT);
	draw_cached_text(camera, 5, u8"2D", Vector2(ws.x + ws.w / 2.0f, ws.y + ws.h / 2.0f), SDL_Color{ 255, 255, 255, 255 }, Text::TextType::Center);

	SDL_Rect tab = top_scene_tab_rect();
	bool tab_hover = point_in_rect(mouse_pos.x, mouse_pos.y, tab);
	draw_fill(r, tab.x, tab.y, tab.w, tab.h, tab_hover ? SDL_Color{ 58, 62, 72, 255 } : C_PANEL);
	draw_fill(r, tab.x, tab.y, tab.w, 2, C_ACCENT);
	draw_cached_text(camera, 6, "level" + std::to_string(edit_level) + ".json", Vector2((float)tab.x + 10, tab.y + 12), C_TEXT);
	draw_line(r, tab.x + tab.w - 20, tab.y + 8, tab.x + tab.w - 12, tab.y + 16, C_TEXT_DIM);
	draw_line(r, tab.x + tab.w - 12, tab.y + 8, tab.x + tab.w - 20, tab.y + 16, C_TEXT_DIM);

	auto draw_icon_button = [&](const SDL_Rect& rc, bool hover) {
		draw_fill(r, rc.x, rc.y, rc.w, rc.h, hover ? SDL_Color{ 58, 62, 72, 255 } : SDL_Color{ 45, 48, 55, 255 });
		draw_frame(r, rc.x, rc.y, rc.w, rc.h, C_BORDER);
	};
	SDL_Rect play_rc = top_play_rect();
	SDL_Rect pause_rc = top_pause_rect();
	SDL_Rect stop_rc = top_stop_rect();
	draw_icon_button(play_rc, point_in_rect(mouse_pos.x, mouse_pos.y, play_rc));
	fill_triangle_right(r, play_rc.x + 13, play_rc.y + 5, 11, 12, C_OK);
	draw_icon_button(pause_rc, point_in_rect(mouse_pos.x, mouse_pos.y, pause_rc));
	draw_fill(r, pause_rc.x + 13, pause_rc.y + 5, 4, 12, C_WARN);
	draw_fill(r, pause_rc.x + 20, pause_rc.y + 5, 4, 12, C_WARN);
	draw_icon_button(stop_rc, point_in_rect(mouse_pos.x, mouse_pos.y, stop_rc));
	draw_fill(r, stop_rc.x + 13, stop_rc.y + 5, 11, 11, C_RED);
}

void EditScene::render_toolbar(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, 0, 28, 1280, 32, C_TOOLBAR);
	draw_fill(r, 0, 59, 1280, 1, C_BORDER);
	for (int i = 0; i < TOOLBAR_ITEM_COUNT; i++) {
		SDL_Rect rc = toolbar_rect(i);
		bool hover = point_in_rect(mouse_pos.x, mouse_pos.y, rc);
		bool active = false;
		switch (TOOLBAR_ITEMS[i].action) {
		case TB_SNAP: active = snap_enabled; break;
		case TB_GRID: active = grid_visible; break;
		case TB_RECT_BRUSH: active = rect_brush_mode; break;
		case TB_METADATA: active = metadata_mode; break;
		default: break;
		}
		SDL_Color bg = active ? C_ACCENT_DARK : (hover ? SDL_Color{ 62, 66, 76, 255 } : SDL_Color{ 54, 57, 65, 255 });
		draw_fill(r, rc.x, rc.y, rc.w, rc.h, bg);
		draw_frame(r, rc.x, rc.y, rc.w, rc.h, active ? C_ACCENT : C_BORDER);
		SDL_Color icon_color = active ? SDL_Color{ 235, 245, 255, 255 } : C_TEXT;
		int ix = rc.x + 4;
		int iy = rc.y + 5;
		switch (TOOLBAR_ITEMS[i].action) {
		case TB_SAVE: draw_floppy_icon(r, ix, iy, icon_color); break;
		case TB_UNDO: draw_arrow_icon(r, ix, iy, false, icon_color); break;
		case TB_REDO: draw_arrow_icon(r, ix, iy, true, icon_color); break;
		case TB_SNAP:
		case TB_GRID: draw_grid_icon(r, ix, iy, 12, icon_color); break;
		case TB_ZOOM_OUT: draw_magnifier_icon(r, ix, iy, -1, icon_color); break;
		case TB_ZOOM_IN: draw_magnifier_icon(r, ix, iy, 1, icon_color); break;
		case TB_ZOOM_RESET: draw_magnifier_icon(r, ix, iy, 0, icon_color); break;
		case TB_CENTER:
			draw_line(r, ix + 6, iy + 1, ix + 6, iy + 11, icon_color);
			draw_line(r, ix + 1, iy + 6, ix + 11, iy + 6, icon_color);
			draw_frame(r, ix + 3, iy + 3, 6, 6, icon_color);
			break;
		case TB_RECT_BRUSH: draw_frame(r, ix + 1, iy + 2, 11, 9, C_WARN); break;
		case TB_METADATA: draw_diamond(r, ix + 6, iy + 6, 5, icon_color); break;
		case TB_PLAYTEST: fill_triangle_right(r, ix + 2, iy + 1, 10, 10, C_OK); break;
		case TB_SWITCH_LEVEL:
			draw_line(r, ix + 1, iy + 4, ix + 11, iy + 4, icon_color);
			draw_line(r, ix + 1, iy + 8, ix + 11, iy + 8, icon_color);
			break;
		case TB_RELOAD:
			draw_line(r, ix + 2, iy + 3, ix + 10, iy + 3, icon_color);
			draw_line(r, ix + 10, iy + 3, ix + 10, iy + 9, icon_color);
			draw_line(r, ix + 2, iy + 9, ix + 10, iy + 9, icon_color);
			draw_line(r, ix + 2, iy + 3, ix + 2, iy + 9, icon_color);
			break;
		default: break;
		}
		draw_cached_text(camera, 16 + i, TOOLBAR_ITEMS[i].label, Vector2((float)rc.x + 21, rc.y + 12),
			active ? SDL_Color{ 255, 255, 255, 255 } : C_TEXT);
	}
}

void EditScene::render_scene_tree(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, 0, (int)TOP_H, (int)LEFT_W, (int)(BOTTOM_Y - TOP_H), C_PANEL);
	draw_fill(r, 0, (int)TREE_HEADER_Y, (int)LEFT_W, 28, C_PANEL_HEADER);
	draw_fill(r, (int)LEFT_W - 1, (int)TOP_H, 1, (int)(BOTTOM_Y - TOP_H), C_BORDER);
	draw_cached_text(camera, 35, u8"Scene", Vector2(10, 74), C_TEXT);
	draw_diamond(r, (int)LEFT_W - 14, 74, 5, C_TEXT_DIM);

	int count = (int)tree_rows.size();
	for (int i = 0; i < TREE_VISIBLE_ROWS; i++) {
		int idx = scene_tree_scroll + i;
		if (idx >= count) break;
		const TreeRow& row = tree_rows[idx];
		int y = (int)TREE_LIST_Y + i * TREE_ROW_H;
		bool selected = false;
		if (row.enemy) {
			selected = std::find(selected_enemies.begin(), selected_enemies.end(), row.enemy) != selected_enemies.end();
		}
		else if (row.item) {
			selected = std::find(selected_items.begin(), selected_items.end(), row.item) != selected_items.end();
		}
		bool hover = mouse_pos.x >= 0 && mouse_pos.x < LEFT_W && mouse_pos.y >= y && mouse_pos.y < y + TREE_ROW_H;
		if (selected) draw_fill(r, 0, y, (int)LEFT_W - 1, TREE_ROW_H, C_ACCENT_DARK);
		else if (hover) draw_fill(r, 0, y, (int)LEFT_W - 1, TREE_ROW_H, SDL_Color{ 52, 56, 64, 255 });

		int indent = 8 + row.depth * 12;
		SDL_Color text_color = selected ? SDL_Color{ 255, 255, 255, 255 } : C_TEXT;
		if (row.kind == 0) {
			draw_frame(r, indent, y + 5, 10, 10, C_TEXT_DIM);
			draw_cached_text(camera, 40 + i, row.label, Vector2((float)indent + 15, (float)y + 10), text_color);
		}
		else if (row.kind == 1) {
			bool expanded = (row.enemy == nullptr && row.item == nullptr && row.label.rfind("Enemies", 0) == 0) ? enemies_expanded : items_expanded;
			if (expanded) fill_triangle_down(r, indent, y + 5, 10, C_TEXT_DIM);
			else fill_triangle_right(r, indent, y + 5, 8, 10, C_TEXT_DIM);
			draw_cached_text(camera, 40 + i, row.label, Vector2((float)indent + 15, (float)y + 10), C_TEXT);
		}
		else if (row.kind == 2) {
			draw_diamond(r, indent + 5, y + 10, 4, SDL_Color{ 236, 150, 96, 255 });
			draw_cached_text(camera, 40 + i, row.label, Vector2((float)indent + 15, (float)y + 10), text_color);
		}
		else {
			draw_frame(r, indent + 1, y + 6, 8, 8, SDL_Color{ 100, 190, 220, 255 });
			draw_cached_text(camera, 40 + i, row.label, Vector2((float)indent + 15, (float)y + 10), text_color);
		}
	}

	if (count > TREE_VISIBLE_ROWS) {
		int track_x = (int)LEFT_W - 7;
		int track_y = (int)TREE_LIST_Y;
		int track_h = TREE_VISIBLE_ROWS * TREE_ROW_H;
		draw_fill(r, track_x, track_y, 4, track_h, SDL_Color{ 26, 28, 33, 255 });
		int thumb_h = std::max(24, track_h * TREE_VISIBLE_ROWS / count);
		int max_scroll = std::max(1, count - TREE_VISIBLE_ROWS);
		int thumb_y = track_y + (track_h - thumb_h) * scene_tree_scroll / max_scroll;
		draw_fill(r, track_x, thumb_y, 4, thumb_h, SDL_Color{ 110, 120, 138, 255 });
	}
}

void EditScene::render_inspector(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, (int)INSPECTOR_X, (int)TOP_H, (int)RIGHT_W, (int)(BOTTOM_Y - TOP_H), C_PANEL);
	draw_fill(r, (int)INSPECTOR_X, (int)TOP_H, (int)RIGHT_W, 28, C_PANEL_HEADER);
	draw_fill(r, (int)INSPECTOR_X, (int)TOP_H, 1, (int)(BOTTOM_Y - TOP_H), C_BORDER);
	draw_frame(r, (int)INSPECTOR_X + 2, (int)TOP_H + 2, (int)RIGHT_W - 4, (int)(BOTTOM_Y - TOP_H) - 4, C_BORDER);
	draw_cached_text(camera, 70, u8"Inspector", Vector2(INSPECTOR_X + 10, 74), C_TEXT);
	draw_diamond(r, (int)(INSPECTOR_X + RIGHT_W - 14), 74, 5, C_TEXT_DIM);

	std::vector<std::string> fields;
	std::vector<std::string> readonly;
	std::string subtitle;
	int active_field = metadata_mode ? metadata_active_field : panel_active_field;
	if (metadata_mode) {
		subtitle = u8"关卡元数据";
		char buf[64];
		std::snprintf(buf, sizeof(buf), u8"出生点 X: %d", (int)std::lround(meta_spawn.x)); fields.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"出生点 Y: %d", (int)std::lround(meta_spawn.y)); fields.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"边界 左: %d", (int)std::lround(meta_bounds.min_x)); fields.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"边界 上: %d", (int)std::lround(meta_bounds.min_y)); fields.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"边界 右: %d", (int)std::lround(meta_bounds.max_x)); fields.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"边界 下: %d", (int)std::lround(meta_bounds.max_y)); fields.push_back(buf);
		readonly.push_back(u8"F3 退出元数据模式");
	}
	else if (!selected_enemies.empty()) {
		Enemy* e = primary_enemy();
		subtitle = u8"敌人: " + e->get_name() + u8" [" + std::to_string(selected_enemies.size()) + u8"]";
		char buf[64];
		fields.push_back(u8"生命上限: " + std::to_string(e->get_max_hp()));
		fields.push_back(u8"攻击力: " + std::to_string(e->get_damagge()));
		std::snprintf(buf, sizeof(buf), u8"缩放: %.2f", e->get_magnification()); fields.push_back(buf);
		fields.push_back(u8"碰撞宽: " + std::to_string((int)std::lround(e->get_hurt_box()->get_size().x)));
		fields.push_back(u8"碰撞高: " + std::to_string((int)std::lround(e->get_hurt_box()->get_size().y)));
		fields.push_back(std::string(u8"重力: ") + (e->get_saved_gravity_enabled() ? u8"开" : u8"关"));
		std::snprintf(buf, sizeof(buf), u8"位置 X: %.1f", e->get_pos().x); readonly.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"位置 Y: %.1f", e->get_pos().y); readonly.push_back(buf);
	}
	else if (!selected_items.empty()) {
		Item* it = primary_item();
		subtitle = u8"物件: " + it->get_name() + u8" [" + std::to_string(selected_items.size()) + u8"]";
		char buf[64];
		std::snprintf(buf, sizeof(buf), u8"缩放: %.2f", it->get_magnification()); fields.push_back(buf);
		fields.push_back(std::string(u8"碰撞: ") + (it->get_is_block() ? u8"开" : u8"关"));
		fields.push_back(u8"碰撞宽: " + std::to_string((int)std::lround(it->get_block_box_size().x)));
		fields.push_back(u8"碰撞高: " + std::to_string((int)std::lround(it->get_block_box_size().y)));
		std::snprintf(buf, sizeof(buf), u8"位置 X: %.1f", it->get_pos().x); readonly.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"位置 Y: %.1f", it->get_pos().y); readonly.push_back(buf);
	}
	else {
		subtitle = u8"未选中对象";
		char buf[96];
		std::snprintf(buf, sizeof(buf), u8"出生点: (%d, %d)", (int)std::lround(meta_spawn.x), (int)std::lround(meta_spawn.y));
		readonly.push_back(buf);
		std::snprintf(buf, sizeof(buf), u8"边界: %d,%d ~ %d,%d", (int)std::lround(meta_bounds.min_x), (int)std::lround(meta_bounds.min_y),
			(int)std::lround(meta_bounds.max_x), (int)std::lround(meta_bounds.max_y));
		readonly.push_back(buf);
		readonly.push_back(u8"点击 Scene 树或视口选择对象");
		readonly.push_back(u8"F3 可编辑关卡元数据");
	}

	draw_cached_text(camera, 71, subtitle, Vector2(INSPECTOR_X + 12, 102), C_TEXT_DIM);
	for (int i = 0; i < (int)fields.size() && i < 8; i++) {
		float center_y = INSPECTOR_FIELD_START_Y + i * INSPECTOR_ROW_H;
		SDL_Rect row_rc{ (int)INSPECTOR_X + 8, (int)(center_y - 10), (int)RIGHT_W - 16, 20 };
		bool active = (i == active_field);
		bool hover = point_in_rect(mouse_pos.x, mouse_pos.y, row_rc);
		if (active) draw_fill(r, row_rc.x, row_rc.y, row_rc.w, row_rc.h, C_ACCENT_DARK);
		else if (hover) draw_fill(r, row_rc.x, row_rc.y, row_rc.w, row_rc.h, SDL_Color{ 52, 56, 64, 255 });
		if (active) draw_fill(r, row_rc.x, row_rc.y, 2, row_rc.h, C_ACCENT);
		draw_cached_text(camera, 72 + i, fields[i], Vector2(INSPECTOR_X + 14, center_y),
			active ? SDL_Color{ 255, 255, 255, 255 } : C_TEXT);
	}
	float ro_y = INSPECTOR_FIELD_START_Y + (float)fields.size() * INSPECTOR_ROW_H + 10.0f;
	for (int i = 0; i < (int)readonly.size() && i < 6; i++) {
		draw_cached_text(camera, 82 + i, readonly[i], Vector2(INSPECTOR_X + 12, ro_y + i * 20.0f), C_TEXT_DIM);
	}

	std::string hint;
	if (metadata_mode) hint = u8"Tab 字段  [ ] 调值  P 出生点";
	else if (!selected_enemies.empty() || !selected_items.empty()) hint = u8"Tab 字段  [ ] 调值  Del 删除";
	else hint = u8"右键/中键平移  滚轮缩放";
	draw_cached_text(camera, 90, hint, Vector2(INSPECTOR_X + RIGHT_W / 2.0f, BOTTOM_Y - 20.0f), C_TEXT_DIM, Text::TextType::Center);
}

void EditScene::render_bottom_panel(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, 0, (int)BOTTOM_Y, 1280, (int)BOTTOM_H, C_PANEL);
	draw_fill(r, 0, (int)BOTTOM_Y, 1280, 22, C_PANEL_HEADER);
	draw_fill(r, 0, (int)BOTTOM_Y, 1280, 1, C_BORDER);

	SDL_Rect tab0 = bottom_tab0_rect();
	SDL_Rect tab1 = bottom_tab1_rect();
	bool hover0 = point_in_rect(mouse_pos.x, mouse_pos.y, tab0);
	bool hover1 = point_in_rect(mouse_pos.x, mouse_pos.y, tab1);
	draw_fill(r, tab0.x, tab0.y, tab0.w, tab0.h, bottom_tab == 0 ? C_PANEL : (hover0 ? SDL_Color{ 54, 58, 66, 255 } : C_PANEL_HEADER));
	draw_fill(r, tab1.x, tab1.y, tab1.w, tab1.h, bottom_tab == 1 ? C_PANEL : (hover1 ? SDL_Color{ 54, 58, 66, 255 } : C_PANEL_HEADER));
	if (bottom_tab == 0) draw_fill(r, tab0.x, tab0.y, tab0.w, 2, C_ACCENT);
	else draw_fill(r, tab1.x, tab1.y, tab1.w, 2, C_ACCENT);
	draw_cached_text(camera, 96, u8"输出", Vector2(tab0.x + tab0.w / 2.0f, tab0.y + 11), bottom_tab == 0 ? C_TEXT : C_TEXT_DIM, Text::TextType::Center);
	draw_cached_text(camera, 97, u8"快捷键", Vector2(tab1.x + tab1.w / 2.0f, tab1.y + 11), bottom_tab == 1 ? C_TEXT : C_TEXT_DIM, Text::TextType::Center);

	if (bottom_tab == 0) {
		int start = std::max(0, (int)log_lines.size() - 4);
		for (int i = 0; i < 4; i++) {
			int idx = start + i;
			std::string line = idx < (int)log_lines.size() ? log_lines[idx] : "";
			if (!line.empty()) {
				line = "- " + line;
				draw_cached_text(camera, 100 + i, line, Vector2(14, BOTTOM_Y + 29.0f + i * 18.0f), i == 3 ? C_TEXT : C_TEXT_DIM);
			}
		}
	}
	else {
		const char* lines[4] = {
			u8"视口: 中键/右键拖动平移  滚轮缩放(以光标为中心)  左键选择/拖动  空白处框选  Shift 加选/减选",
			u8"放置: 1-9/字母=物件  小键盘0-8=敌人  F1吸附  F2矩形刷  F3元数据(Tab字段 [ ]调值 P出生点)",
			u8"编辑: Ctrl+C/V复制粘贴  Ctrl+Z/Y撤销重做  Ctrl+S/Enter保存  Del删除  方向键移动  +/-缩放",
			u8"关卡: F5试玩(保存后)  F6保存并切关  F9重载  Esc取消模式/保存回菜单  顶部工具栏可点击"
		};
		for (int i = 0; i < 4; i++) {
			draw_cached_text(camera, 100 + i, lines[i], Vector2(14, BOTTOM_Y + 29.0f + i * 18.0f), C_TEXT_DIM);
		}
	}
}

void EditScene::render_status_bar(Camera& camera) {
	if (!ui_font) return;
	SDL_Renderer* r = camera.renderer;
	draw_fill(r, 0, (int)STATUS_Y, 1280, (int)STATUS_H, C_PANEL_DARK);
	draw_fill(r, 0, (int)STATUS_Y, 1280, 1, C_BORDER);

	bool active_msg = status_timer > 0.0f && !status_message.empty();
	std::string left = active_msg ? status_message : u8"就绪";
	draw_cached_text(camera, 110, left, Vector2(10, STATUS_Y + 11), active_msg ? C_WARN : C_TEXT_DIM);

	int sel = (int)selected_enemies.size() + (int)selected_items.size();
	int wx = 0, wy = 0;
	if (mouse_in_viewport()) {
		Vector2 w = get_mouse_world();
		wx = (int)std::lround(w.x);
		wy = (int)std::lround(w.y);
	}
	char buf[220];
	std::snprintf(buf, sizeof(buf), u8"level%d   选中 %d   世界 %d,%d   缩放 %d%%   吸附:%s   敌 %d 物 %d",
		edit_level, sel, wx, wy, (int)std::lround(view_zoom * 100.0f),
		snap_enabled ? u8"开" : u8"关",
		(int)LevelMgr::instance()->get_enemy_list().size(),
		(int)LevelMgr::instance()->get_item_list().size());
	draw_cached_text(camera, 111, buf, Vector2(1270, STATUS_Y + 20), C_TEXT_DIM, Text::TextType::Right);
}

void EditScene::toggle_rect_brush() {
	if (!selected_items.empty()) {
		record_brush(primary_item());
	}
	if (!has_brush_item) {
		set_status(u8"请先放置或选中一个物件作为矩形刷笔刷");
		return;
	}
	rect_brush_mode = !rect_brush_mode;
	if (rect_brush_mode) {
		metadata_mode = false;
		set_status(u8"矩形批量刷: " + brush_item_name + u8"（左键拖拽矩形，F2退出）");
	}
	else {
		set_status(u8"已退出矩形批量刷");
	}
}

void EditScene::toggle_metadata() {
	metadata_mode = !metadata_mode;
	metadata_active_field = 0;
	if (metadata_mode) {
		rect_brush_mode = false;
		set_status(u8"元数据模式：Tab切换字段，[ ]调整，P设出生点为鼠标，F3退出");
	}
	else {
		set_status(u8"已退出元数据模式");
	}
}

void EditScene::handle_toolbar_action(int action) {
	Vector2 view_center(VIEW_X + VIEW_W / 2.0f, VIEW_Y + VIEW_H / 2.0f);
	switch (action) {
	case TB_SAVE:
		save();
		break;
	case TB_UNDO:
		undo();
		break;
	case TB_REDO:
		redo();
		break;
	case TB_SNAP:
		snap_enabled = !snap_enabled;
		set_status(snap_enabled ? u8"网格吸附: 开" : u8"网格吸附: 关");
		break;
	case TB_GRID:
		grid_visible = !grid_visible;
		set_status(grid_visible ? u8"已显示网格" : u8"已隐藏网格");
		break;
	case TB_ZOOM_OUT:
		zoom_view(1.0f / 1.25f, view_center);
		break;
	case TB_ZOOM_IN:
		zoom_view(1.25f, view_center);
		break;
	case TB_ZOOM_RESET:
		zoom_view(1.0f / view_zoom, view_center);
		break;
	case TB_CENTER:
		if (has_selection()) {
			Vector2 target = !selected_enemies.empty() ? primary_enemy()->get_pos() : primary_item()->get_pos();
			center_view_on(target);
			set_status(u8"视图已居中到选中对象");
		}
		else {
			center_view_on(meta_spawn);
			set_status(u8"视图已居中到出生点");
		}
		break;
	case TB_RECT_BRUSH:
		toggle_rect_brush();
		break;
	case TB_METADATA:
		toggle_metadata();
		break;
	case TB_PLAYTEST:
		enter_playtest();
		break;
	case TB_SWITCH_LEVEL:
		if (!save()) return;
		edit_level = (edit_level >= MAX_LEVEL) ? MIN_LEVEL : edit_level + 1;
		undo_stack.clear();
		redo_stack.clear();
		load_edit_level(edit_level);
		set_status(u8"已切换到 level" + std::to_string(edit_level));
		break;
	case TB_RELOAD:
		undo_stack.clear();
		redo_stack.clear();
		load_edit_level(edit_level);
		set_status(u8"已重新加载 level" + std::to_string(edit_level));
		break;
	default:
		break;
	}
}

bool EditScene::handle_ui_click(int x, int y) {
	Vector2 p((float)x, (float)y);
	if (y < 28) {
		if (point_in_rect(p.x, p.y, top_play_rect())) { enter_playtest(); return true; }
		if (point_in_rect(p.x, p.y, top_pause_rect())) {
			set_status(u8"编辑器未在运行试玩，暂停仅在 F5 试玩中可用");
			return true;
		}
		if (point_in_rect(p.x, p.y, top_stop_rect())) {
			set_status(u8"当前未在试玩；F9 可重载当前关卡");
			return true;
		}
		if (point_in_rect(p.x, p.y, top_scene_tab_rect()) || point_in_rect(p.x, p.y, top_workspace_rect())) {
			scroll_tree_to_selected();
			return true;
		}
		for (int i = 0; i < 5; i++) {
			if (point_in_rect(p.x, p.y, top_menu_rect(i))) {
				switch (i) {
				case 0: set_status(u8"文件：Ctrl+S / Enter 保存，F9 重载，Esc 保存并返回菜单"); break;
				case 1: set_status(u8"编辑：Ctrl+Z/Y 撤销重做，Ctrl+C/V 复制粘贴，Del 删除"); break;
				case 2: set_status(u8"视图：滚轮缩放，中键/右键平移，F1 吸附，工具栏切换网格"); break;
				case 3: set_status(u8"关卡：F6 保存并切换关卡，F3 元数据，F5 试玩"); break;
				default: set_status(u8"帮助：详见底部「快捷键」面板"); break;
				}
				return true;
			}
		}
		return true;
	}
	if (y >= 28 && y < 60) {
		for (int i = 0; i < TOOLBAR_ITEM_COUNT; i++) {
			if (point_in_rect(p.x, p.y, toolbar_rect(i))) {
				handle_toolbar_action(TOOLBAR_ITEMS[i].action);
				return true;
			}
		}
		return true;
	}
	if (x < (int)LEFT_W && y >= (int)TOP_H && y < (int)BOTTOM_Y) {
		if (y >= (int)TREE_LIST_Y) {
			int row_index = scene_tree_scroll + (y - (int)TREE_LIST_Y) / TREE_ROW_H;
			if (row_index >= 0 && row_index < (int)tree_rows.size()) {
				const TreeRow& row = tree_rows[row_index];
				bool shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
				if (row.kind == 0) {
					center_view_on(meta_spawn);
					set_status(u8"视图已居中到出生点");
				}
				else if (row.kind == 1) {
					if (row.enemy == nullptr && row.item == nullptr && row.label.rfind("Enemies", 0) == 0) enemies_expanded = !enemies_expanded;
					else items_expanded = !items_expanded;
					rebuild_tree_rows();
				}
				else if (row.kind == 2 && row.enemy) {
					if (shift) toggle_selection(row.enemy, nullptr);
					else {
						select_only(row.enemy, nullptr);
						Vector2 pos = row.enemy->get_pos();
						float right = window_pos.x + VIEW_W / view_zoom;
						float bottom = window_pos.y + VIEW_H / view_zoom;
						if (pos.x < window_pos.x || pos.x > right || pos.y < window_pos.y || pos.y > bottom) {
							center_view_on(pos);
						}
					}
				}
				else if (row.kind == 3 && row.item) {
					if (shift) toggle_selection(nullptr, row.item);
					else {
						select_only(nullptr, row.item);
						Vector2 pos = row.item->get_pos();
						float right = window_pos.x + VIEW_W / view_zoom;
						float bottom = window_pos.y + VIEW_H / view_zoom;
						if (pos.x < window_pos.x || pos.x > right || pos.y < window_pos.y || pos.y > bottom) {
							center_view_on(pos);
						}
					}
				}
			}
		}
		return true;
	}
	if (x >= (int)INSPECTOR_X && y >= (int)TOP_H && y < (int)BOTTOM_Y) {
		int field_count = metadata_mode ? 6 : (!selected_enemies.empty() ? 6 : (!selected_items.empty() ? 4 : 0));
		int row = (int)std::lround((y - INSPECTOR_FIELD_START_Y) / INSPECTOR_ROW_H);
		if (row >= 0 && row < field_count) {
			float center_y = INSPECTOR_FIELD_START_Y + row * INSPECTOR_ROW_H;
			if (std::fabs(y - center_y) <= 11.0f) {
				if (metadata_mode) metadata_active_field = row;
				else panel_active_field = row;
				ResMgr::instance()->play_sfx("ui_switch");
			}
		}
		return true;
	}
	if (y >= (int)BOTTOM_Y && y < (int)STATUS_Y) {
		if (point_in_rect(p.x, p.y, bottom_tab0_rect())) bottom_tab = 0;
		else if (point_in_rect(p.x, p.y, bottom_tab1_rect())) bottom_tab = 1;
		return true;
	}
	return false;
}

void EditScene::on_input(const SDL_Event& msg) {
	if (msg.type == SDL_WINDOWEVENT) {
		if (msg.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
			msg.window.event == SDL_WINDOWEVENT_HIDDEN) {
			is_left_button_down = false;
			is_right_button_down = false;
			is_middle_button_down = false;
			is_panning = false;
			is_dragging = false;
			drag_snapshot_taken = false;
			marquee_active = false;
		}
		return;
	}

	if (msg.type == SDL_MOUSEMOTION) {
		mouse_pos = Vector2(msg.motion.x, msg.motion.y);
		Vector2 mouse_motion = Vector2(msg.motion.xrel, msg.motion.yrel);

		// 中键 / 右键拖动平移视口（按缩放比例换算回世界坐标）
		if (is_panning && (is_right_button_down || is_middle_button_down)) {
			window_pos.x -= mouse_motion.x / view_zoom;
			window_pos.y -= mouse_motion.y / view_zoom;
			return;
		}

		if (is_left_button_down) {
			if (rect_brush_mode && marquee_active) {
				marquee_end_world = get_mouse_world();
			}
			else if (is_dragging && (drag_anchor_enemy || drag_anchor_item)) {
				if (mouse_motion.x != 0 || mouse_motion.y != 0) {
					if (!drag_snapshot_taken) {
						push_history();
						drag_snapshot_taken = true;
					}
					Vector2 desired = get_mouse_world() - drag_offset;
					if (snap_enabled) desired = snap_pos(desired);
					Vector2 delta = desired - drag_anchor_initial;
					for (auto& [enemy, start] : drag_enemy_starts) {
						if (enemy) enemy->set_pos(start + delta);
					}
					for (auto& [item, start] : drag_item_starts) {
						if (item) item->set_pos(start + delta);
					}
				}
			}
			else if (marquee_active) {
				marquee_end_world = get_mouse_world();
			}
		}
		return;
	}

	if (msg.type == SDL_MOUSEWHEEL) {
		if (msg.wheel.y != 0) {
			if (mouse_pos.x < LEFT_W && mouse_pos.y >= TREE_LIST_Y && mouse_pos.y < BOTTOM_Y) {
				scene_tree_scroll -= msg.wheel.y * 3;
				if (scene_tree_scroll < 0) scene_tree_scroll = 0;
			}
			else if (mouse_in_viewport()) {
				float factor = std::pow(1.1f, (float)msg.wheel.y);
				zoom_view(factor, mouse_pos);
			}
		}
		return;
	}

	if (msg.type == SDL_MOUSEBUTTONDOWN) {
		if (msg.button.button == SDL_BUTTON_LEFT) {
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			// 先处理编辑器面板/工具栏点击，避免穿透到视口
			if (handle_ui_click(msg.button.x, msg.button.y)) {
				return;
			}
			if (!mouse_in_viewport()) return;
			is_left_button_down = true;
			Vector2 world_pos = get_mouse_world();

			if (rect_brush_mode) {
				marquee_active = true;
				marquee_additive = false;
				marquee_start_world = world_pos;
				marquee_end_world = world_pos;
				is_dragging = false;
				return;
			}

			Enemy* enemy = nullptr;
			Item* item = nullptr;
			find_at(world_pos, enemy, item);
			bool shift = (SDL_GetModState() & KMOD_SHIFT) != 0;

			if (enemy || item) {
				bool was_selected = (enemy && std::find(selected_enemies.begin(), selected_enemies.end(), enemy) != selected_enemies.end()) ||
					(item && std::find(selected_items.begin(), selected_items.end(), item) != selected_items.end());
				if (shift) {
					toggle_selection(enemy, item);
					bool still_selected = (enemy && std::find(selected_enemies.begin(), selected_enemies.end(), enemy) != selected_enemies.end()) ||
						(item && std::find(selected_items.begin(), selected_items.end(), item) != selected_items.end());
					if (still_selected) begin_drag(enemy, item);
					else {
						is_dragging = false;
					}
				}
				else {
					if (!was_selected) select_only(enemy, item);
					begin_drag(enemy, item);
				}
			}
			else {
				marquee_active = true;
				marquee_additive = shift;
				marquee_start_world = world_pos;
				marquee_end_world = world_pos;
				is_dragging = false;
				if (!shift) clear_selection();
			}
		}
		else if (msg.button.button == SDL_BUTTON_RIGHT) {
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			if (mouse_in_viewport()) {
				is_right_button_down = true;
				is_panning = true;
			}
		}
		else if (msg.button.button == SDL_BUTTON_MIDDLE) {
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			if (mouse_in_viewport()) {
				is_middle_button_down = true;
				is_panning = true;
			}
		}
		return;
	}

	if (msg.type == SDL_MOUSEBUTTONUP) {
		if (msg.button.button == SDL_BUTTON_LEFT) {
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			if (marquee_active) {
				if (rect_brush_mode) {
					marquee_end_world = get_mouse_world();
					fill_rect_with_brush(marquee_start_world, marquee_end_world);
				}
				else {
					marquee_end_world = get_mouse_world();
					select_in_marquee(marquee_start_world, marquee_end_world, marquee_additive);
				}
				marquee_active = false;
			}
			is_left_button_down = false;
			is_dragging = false;
			drag_snapshot_taken = false;
			drag_anchor_enemy = nullptr;
			drag_anchor_item = nullptr;
			drag_enemy_starts.clear();
			drag_item_starts.clear();
		}
		else if (msg.button.button == SDL_BUTTON_RIGHT) {
			is_right_button_down = false;
			if (!is_middle_button_down) is_panning = false;
		}
		else if (msg.button.button == SDL_BUTTON_MIDDLE) {
			is_middle_button_down = false;
			if (!is_right_button_down) is_panning = false;
		}
		return;
	}

	if (msg.type != SDL_KEYDOWN) return;
	if (msg.key.repeat) return;

	SDL_Keycode sym = msg.key.keysym.sym;
	SDL_Keymod mod = (SDL_Keymod)msg.key.keysym.mod;

	// 快捷键优先处理，避免 Ctrl+字母 同时触发物件放置
	if (mod & KMOD_CTRL) {
		switch (sym) {
		case SDLK_z:
			if (mod & KMOD_SHIFT) redo();
			else undo();
			return;
		case SDLK_y:
			redo();
			return;
		case SDLK_s:
			save();
			return;
		case SDLK_c:
			copy_selected();
			return;
		case SDLK_v:
			paste_clipboard();
			return;
		default:
			return;
		}
	}

	switch (sym) {
	case SDLK_ESCAPE:
		if (rect_brush_mode || metadata_mode) {
			rect_brush_mode = false;
			metadata_mode = false;
			marquee_active = false;
			set_status(u8"已退出编辑模式");
			return;
		}
		if (save()) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
		}
		return;
	case SDLK_F1:
		snap_enabled = !snap_enabled;
		set_status(snap_enabled ? u8"网格吸附: 开" : u8"网格吸附: 关");
		return;
	case SDLK_F2:
		toggle_rect_brush();
		return;
	case SDLK_F3:
		toggle_metadata();
		return;
	case SDLK_F5:
		enter_playtest();
		return;
	case SDLK_F6:
		if (!save()) return;
		edit_level = (edit_level >= MAX_LEVEL) ? MIN_LEVEL : edit_level + 1;
		undo_stack.clear();
		redo_stack.clear();
		load_edit_level(edit_level);
		set_status(u8"已切换到 level" + std::to_string(edit_level));
		return;
	case SDLK_F9:
		undo_stack.clear();
		redo_stack.clear();
		load_edit_level(edit_level);
		set_status(u8"已重新加载 level" + std::to_string(edit_level));
		return;
	case SDLK_RETURN:
	case SDLK_KP_ENTER:
		save();
		return;
	case SDLK_TAB:
		cycle_panel_field((mod & KMOD_SHIFT) ? -1 : 1);
		return;
	case SDLK_LEFTBRACKET:
		adjust_selected_property(-1);
		return;
	case SDLK_RIGHTBRACKET:
		adjust_selected_property(1);
		return;
	case SDLK_p:
		if (metadata_mode) {
			select_metadata_spawn_from_mouse();
			return;
		}
		break;
	case SDLK_BACKSPACE:
	case SDLK_DELETE:
		delete_selected();
		return;
	case SDLK_EQUALS:
	case SDLK_PLUS:
	case SDLK_KP_PLUS:
		scale_selected(0.1f);
		return;
	case SDLK_MINUS:
	case SDLK_KP_MINUS:
		scale_selected(-0.1f);
		return;
	case SDLK_UP:
	case SDLK_DOWN:
	case SDLK_LEFT:
	case SDLK_RIGHT:
	{
		Vector2 move_axis;
		if (sym == SDLK_UP) move_axis.y -= 1;
		if (sym == SDLK_DOWN) move_axis.y += 1;
		if (sym == SDLK_LEFT) move_axis.x -= 1;
		if (sym == SDLK_RIGHT) move_axis.x += 1;
		move_selected(move_axis);
		return;
	}
	default:
		break;
	}

	if (metadata_mode || rect_brush_mode) return;
	if (!mouse_in_viewport()) {
		set_status(u8"请将鼠标移入中央视口后再放置对象");
		return;
	}

	// 放置物件 / 敌人：以鼠标当前位置落点
	Vector2 place_pos = get_mouse_world();
	if (snap_enabled) place_pos = snap_pos(place_pos);

	auto place_item = [&](Item* item) {
		if (!item) return;
		push_history();
		LevelMgr::instance()->add_item(item);
		clear_selection();
		selected_items.push_back(item);
		record_brush(item);
		set_status(u8"已放置物件: " + item->get_name());
	};
	auto place_enemy = [&](Enemy* enemy) {
		if (!enemy) return;
		push_history();
		enemy->set_gravity_enabled(false);
		enemy->set_velocity(Vector2(0, 0));
		LevelMgr::instance()->add_enemy(enemy);
		clear_selection();
		selected_enemies.push_back(enemy);
		set_status(u8"已放置敌人: " + enemy->get_name());
	};

	std::string item_name;
	switch (sym) {
	case SDLK_1:	place_item(new grass_plant(place_pos));		return;
	case SDLK_2:	place_item(new grass_plant2(place_pos));	return;
	case SDLK_3:	place_item(new plant(place_pos));			return;
	case SDLK_4:	place_item(new plant2(place_pos));			return;
	case SDLK_5:	item_name = "notebook";					break;
	case SDLK_6:	item_name = "background_cloud3";		break;
	case SDLK_7:	item_name = "background_layer";			break;
	case SDLK_8:	place_item(new stream(place_pos));			return;
	case SDLK_9:	place_item(new waterfall(place_pos));		return;
	case SDLK_a:	item_name = "tree1";					break;
	case SDLK_b:	item_name = "YellowCat";				break;
	case SDLK_c:	item_name = "stump";					break;
	case SDLK_d:	item_name = "taboret";					break;
	case SDLK_e:	item_name = "streelight";				break;
	case SDLK_f:	item_name = "trunk";					break;
	case SDLK_g:	item_name = "background1";				break;
	case SDLK_h:	item_name = "background2";				break;
	case SDLK_i:	item_name = "BoxCat";					break;
	case SDLK_j:	place_item(new bridge_left(place_pos));		return;
	case SDLK_k:	place_item(new bridge_mid(place_pos));		return;
	case SDLK_l:	place_item(new bridge_right(place_pos));	return;
	case SDLK_m:	item_name = "bush1";					break;
	case SDLK_n:	item_name = "bush2";					break;
	case SDLK_o:	item_name = "flower_blue";				break;
	case SDLK_p:	item_name = "lemongrass";				break;
	case SDLK_q:	item_name = "lemongrasses";			break;
	case SDLK_r:	item_name = "lotus";					break;
	case SDLK_s:	item_name = "mushroom1";				break;
	case SDLK_t:	item_name = "mushroom2";				break;
	case SDLK_u:	item_name = "mushroom3";				break;
	case SDLK_v:	item_name = "mushroom4";				break;
	case SDLK_w:	item_name = "mushroom5";				break;
	case SDLK_x:	item_name = "red_spider_lily";			break;
	case SDLK_y:	item_name = "rock_1";					break;
	case SDLK_z:	item_name = "next_level_right";			break;
	case SDLK_KP_0:	place_enemy(new FlyingEye(place_pos));		return;
	case SDLK_KP_1:	place_enemy(new Goblin(place_pos));		return;
	case SDLK_KP_2:	place_enemy(new Mushroom(place_pos));		return;
	case SDLK_KP_3:	place_enemy(new Skeleton(place_pos));		return;
	case SDLK_KP_4:	place_enemy(new SpriteSheets(place_pos));	return;
	case SDLK_KP_5:	place_enemy(new Ninja(place_pos));		return;
	case SDLK_KP_6:	place_enemy(new Minotaur(place_pos));		return;
	case SDLK_KP_7:	place_enemy(new Slime1(place_pos));		return;
	case SDLK_KP_8:	place_enemy(new Slime2(place_pos));		return;
	}
	if (!item_name.empty()) {
		place_item(new Item(item_name, place_pos));
	}
}

void EditScene::record_brush(Item* item) {
	if (!item) return;
	brush_item_name = item->get_name();
	brush_item_template = item->to_json();
	has_brush_item = true;
}

void EditScene::fill_rect_with_brush(const Vector2& a, const Vector2& b) {
	if (!has_brush_item) {
		set_status(u8"没有可用笔刷物件");
		return;
	}
	if (std::abs(a.x - b.x) < 4.0f && std::abs(a.y - b.y) < 4.0f) return;
	Vector2 p1 = snap_enabled ? snap_pos(a) : a;
	Vector2 p2 = snap_enabled ? snap_pos(b) : b;
	float min_x = std::min(p1.x, p2.x);
	float max_x = std::max(p1.x, p2.x);
	float min_y = std::min(p1.y, p2.y);
	float max_y = std::max(p1.y, p2.y);
	const float step = GRID_SIZE;
	int cols = (int)std::floor((max_x - min_x) / step) + 1;
	int rows = (int)std::floor((max_y - min_y) / step) + 1;
	if (cols * rows > 4000) {
		set_status(u8"矩形刷数量过多(" + std::to_string(cols * rows) + u8")，请缩小范围");
		return;
	}
	push_history();
	int count = 0;
	for (int row = 0; row < rows; row++) {
		for (int col = 0; col < cols; col++) {
			nlohmann::json piece = brush_item_template;
			piece["pos"] = { min_x + col * step, min_y + row * step };
			Item* item = new Item(piece);
			LevelMgr::instance()->add_item(item);
			count++;
		}
	}
	clear_selection();
	set_status(u8"矩形批量放置 " + std::to_string(count) + u8" 个 " + brush_item_name);
}

void EditScene::copy_selected() {
	clipboard_enemies.clear();
	clipboard_items.clear();
	for (Enemy* enemy : selected_enemies) {
		if (enemy) clipboard_enemies.push_back(enemy->to_json());
	}
	for (Item* item : selected_items) {
		if (item) clipboard_items.push_back(item->to_json());
	}
	paste_count = 0;
	if (clipboard_enemies.empty() && clipboard_items.empty()) {
		set_status(u8"没有可复制的对象");
	}
	else {
		set_status(u8"已复制 " + std::to_string(clipboard_enemies.size() + clipboard_items.size()) + u8" 个对象");
	}
}

void EditScene::paste_clipboard() {
	if (clipboard_enemies.empty() && clipboard_items.empty()) {
		set_status(u8"剪贴板为空");
		return;
	}
	push_history();
	paste_count++;
	float offset_x = GRID_SIZE * paste_count;
	clear_selection();
	for (nlohmann::json piece : clipboard_enemies) {
		if (piece.contains("pos_revive") && piece["pos_revive"].is_array() && piece["pos_revive"].size() >= 2) {
			piece["pos_revive"][0] = piece["pos_revive"][0].get<float>() + offset_x;
		}
		Enemy* enemy = new Enemy(piece);
		enemy->set_gravity_enabled(false);
		enemy->set_velocity(Vector2(0, 0));
		LevelMgr::instance()->add_enemy(enemy);
		selected_enemies.push_back(enemy);
	}
	for (nlohmann::json piece : clipboard_items) {
		if (piece.contains("pos") && piece["pos"].is_array() && piece["pos"].size() >= 2) {
			piece["pos"][0] = piece["pos"][0].get<float>() + offset_x;
		}
		Item* item = new Item(piece);
		LevelMgr::instance()->add_item(item);
		selected_items.push_back(item);
	}
	panel_active_field = 0;
	set_status(u8"已粘贴 " + std::to_string(selected_enemies.size() + selected_items.size()) + u8" 个对象");
}

void EditScene::cycle_panel_field(int dir) {
	auto wrap = [](int value, int count) {
		if (count <= 0) return 0;
		int r = value % count;
		return r < 0 ? r + count : r;
	};
	if (metadata_mode) {
		metadata_active_field = wrap(metadata_active_field + dir, 6);
	}
	else if (!selected_enemies.empty()) {
		panel_active_field = wrap(panel_active_field + dir, 6);
	}
	else if (!selected_items.empty()) {
		panel_active_field = wrap(panel_active_field + dir, 4);
	}
	else {
		set_status(u8"没有选中对象；按 F3 可编辑关卡元数据");
	}
}

void EditScene::adjust_selected_property(int dir) {
	if (metadata_mode) {
		adjust_metadata(dir);
		return;
	}
	if (!has_selection()) {
		set_status(u8"请先选中对象");
		return;
	}
	push_history();
	if (!selected_enemies.empty()) {
		int field = std::min(panel_active_field, 5);
		for (Enemy* e : selected_enemies) {
			if (!e) continue;
			switch (field) {
			case 0: {
				int d = dir * 5;
				if (e->get_max_hp() + d >= 1) e->plus_max_hp(d);
				break;
			}
			case 1: {
				int d = dir;
				if (e->get_damagge() + d >= 0) e->plus_attack(d);
				break;
			}
			case 2:
				e->plus_magnification(dir * 0.1f);
				break;
			case 3:
			case 4: {
				Vector2 s = e->get_hurt_box()->get_size();
				if (field == 3) s.x = std::max(4.0f, s.x + dir * 4.0f);
				else s.y = std::max(4.0f, s.y + dir * 4.0f);
				e->get_hurt_box()->set_size(s);
				e->get_block_box()->set_size(s);
				break;
			}
			case 5:
				e->set_saved_gravity_enabled(!e->get_saved_gravity_enabled());
				e->set_gravity_enabled(false);
				break;
			}
		}
		set_status(u8"已调整敌人属性字段 " + std::to_string(field));
	}
	else if (!selected_items.empty()) {
		int field = std::min(panel_active_field, 3);
		for (Item* i : selected_items) {
			if (!i) continue;
			switch (field) {
			case 0:
				i->plus_magnification(dir * 0.1f);
				break;
			case 1:
				i->set_is_block(!i->get_is_block());
				break;
			case 2:
			case 3: {
				Vector2 s = i->get_block_box_size();
				if (field == 2) s.x = std::max(0.0f, s.x + dir * 4.0f);
				else s.y = std::max(0.0f, s.y + dir * 4.0f);
				i->set_block_box_size(s);
				break;
			}
			}
		}
		set_status(u8"已调整物件属性字段 " + std::to_string(field));
	}
}

void EditScene::apply_metadata_to_level() {
	LevelMgr::instance()->set_spawn_point(meta_spawn);
	LevelMgr::instance()->set_level_bounds(meta_bounds);
}

void EditScene::adjust_metadata(int dir) {
	push_history();
	float step = GRID_SIZE;
	switch (metadata_active_field) {
	case 0: meta_spawn.x += dir * step; break;
	case 1: meta_spawn.y += dir * step; break;
	case 2: meta_bounds.min_x += dir * step; if (meta_bounds.min_x >= meta_bounds.max_x) meta_bounds.max_x = meta_bounds.min_x + step; break;
	case 3: meta_bounds.min_y += dir * step; if (meta_bounds.min_y >= meta_bounds.max_y) meta_bounds.max_y = meta_bounds.min_y + step; break;
	case 4: meta_bounds.max_x += dir * step; if (meta_bounds.max_x <= meta_bounds.min_x) meta_bounds.min_x = meta_bounds.max_x - step; break;
	case 5: meta_bounds.max_y += dir * step; if (meta_bounds.max_y <= meta_bounds.min_y) meta_bounds.min_y = meta_bounds.max_y - step; break;
	}
	apply_metadata_to_level();
	set_status(u8"元数据字段 " + std::to_string(metadata_active_field) + u8" 已调整");
}

void EditScene::select_metadata_spawn_from_mouse() {
	Vector2 p = get_mouse_world();
	if (snap_enabled) p = snap_pos(p);
	push_history();
	meta_spawn = p;
	metadata_active_field = 0;
	apply_metadata_to_level();
	set_status(u8"出生点设为鼠标位置");
}

void EditScene::delete_selected() {
	if (!has_selection()) {
		set_status(u8"请先选中要删除的元素");
		return;
	}
	push_history();
	int enemy_count = (int)selected_enemies.size();
	int item_count = (int)selected_items.size();
	auto enemies = selected_enemies;
	auto items = selected_items;
	clear_selection();
	for (Enemy* enemy : enemies) {
		if (enemy) LevelMgr::instance()->remove_enemy(enemy);
	}
	for (Item* item : items) {
		if (item) LevelMgr::instance()->destory_item(item);
	}
	set_status(u8"已删除 " + std::to_string(enemy_count) + u8" 个敌人, " + std::to_string(item_count) + u8" 个物件");
}

void EditScene::scale_selected(float delta) {
	if (!has_selection()) {
		set_status(u8"请先选中要缩放的对象");
		return;
	}
	push_history();
	for (Enemy* enemy : selected_enemies) {
		if (enemy) enemy->plus_magnification(delta);
	}
	for (Item* item : selected_items) {
		if (item) item->plus_magnification(delta);
	}
	set_status(u8"已缩放选中对象");
}

void EditScene::move_selected(const Vector2& axis) {
	if (!has_selection()) {
		set_status(u8"请先选中要移动的对象");
		return;
	}
	push_history();
	float step = snap_enabled ? GRID_SIZE : 4.0f;
	Vector2 delta = axis * step;
	for (Enemy* enemy : selected_enemies) {
		if (!enemy) continue;
		Vector2 target = enemy->get_pos() + delta;
		if (snap_enabled) target = snap_pos(target);
		enemy->set_pos(target);
	}
	for (Item* item : selected_items) {
		if (!item) continue;
		Vector2 target = item->get_pos() + delta;
		if (snap_enabled) target = snap_pos(target);
		item->set_pos(target);
	}
}

nlohmann::json EditScene::build_level_json() const {
	nlohmann::json json;
	json["enemy"] = nlohmann::json::object();
	json["item"] = nlohmann::json::object();
	json["meta"] = nlohmann::json{
		{"spawn", { meta_spawn.x, meta_spawn.y }},
		{"bounds", { meta_bounds.min_x, meta_bounds.min_y, meta_bounds.max_x, meta_bounds.max_y }}
	};

	for (Enemy* enemy : LevelMgr::instance()->get_enemy_list()) {
		if (!enemy) continue;

		nlohmann::json enemy_json = enemy->to_json();
		std::string enemy_name = enemy_json["name"];
		auto& enemy_entry = json["enemy"][enemy_name];

		if (!enemy_entry["pos_revive"].is_array()) {
			enemy_entry["pos_revive"] = nlohmann::json::array();
		}
		if (!enemy_entry["animation_magnification"].is_array()) {
			enemy_entry["animation_magnification"] = nlohmann::json::array();
		}

		enemy_entry["pos_revive"].push_back(enemy_json["pos_revive"]);
		enemy_entry["animation_magnification"].push_back(enemy_json["animation_magnification"]);

		if (enemy_entry["hit_box_size"].is_null()) {
			enemy_entry["hit_box_size"] = enemy_json["hit_box_size"];
		}
		if (enemy_entry["hurt_box_size"].is_null()) {
			enemy_entry["hurt_box_size"] = enemy_json["hurt_box_size"];
		}
		if (enemy_entry["max_hp"].is_null()) {
			enemy_entry["max_hp"] = enemy_json["max_hp"];
		}
		if (enemy_entry["animation_frame_delta"].is_null()) {
			enemy_entry["animation_frame_delta"] = enemy_json["animation_frame_delta"];
		}
		if (enemy_entry["attack"].is_null()) {
			enemy_entry["attack"] = enemy_json["attack"];
		}
		if (enemy_entry["enable_gravity"].is_null()) {
			enemy_entry["enable_gravity"] = enemy_json["enable_gravity"];
		}
	}

	for (Item* item : LevelMgr::instance()->get_item_list()) {
		if (!item) continue;

		nlohmann::json item_json = item->to_json();
		std::string item_name = item_json["name"];
		auto& item_entry = json["item"][item_name];

		if (!item_entry["pos"].is_array()) {
			item_entry["pos"] = nlohmann::json::array();
		}
		if (!item_entry["animation_magnification"].is_array()) {
			item_entry["animation_magnification"] = nlohmann::json::array();
		}

		item_entry["pos"].push_back(item_json["pos"]);
		item_entry["animation_magnification"].push_back(item_json["animation_magnification"]);

		if (item_entry["is_block"].is_null()) {
			item_entry["is_block"] = item_json["is_block"];
		}
		if (item_entry["block_box_size"].is_null()) {
			item_entry["block_box_size"] = item_json["block_box_size"];
		}
		if (item_entry["animation_frame_delta"].is_null()) {
			item_entry["animation_frame_delta"] = item_json["animation_frame_delta"];
		}
		if (item_entry["relative_camera_speed"].is_null()) {
			item_entry["relative_camera_speed"] = 1.0f;
		}
	}

	return json;
}

void EditScene::apply_level_json(const nlohmann::json& json) {
	LevelMgr::instance()->clear_objects();
	clear_selection();
	marquee_active = false;

	auto enemy_root = json.find("enemy");
	if (enemy_root != json.end() && enemy_root->is_object()) {
		for (auto& [enemy_name, enemy_group] : enemy_root->items()) {
			if (!enemy_group.contains("pos_revive") || !enemy_group["pos_revive"].is_array()) continue;
			size_t count = enemy_group["pos_revive"].size();
			for (size_t i = 0; i < count; i++) {
				nlohmann::json enemy_piece;
				enemy_piece["name"] = enemy_name;
				enemy_piece["pos_revive"] = enemy_group["pos_revive"][i];
				enemy_piece["hit_box_size"] = enemy_group.contains("hit_box_size") ? enemy_group["hit_box_size"] : nlohmann::json::array({ 100.0, 120.0 });
				enemy_piece["hurt_box_size"] = enemy_group.contains("hurt_box_size") ? enemy_group["hurt_box_size"] : nlohmann::json::array({ 60.0, 100.0 });
				enemy_piece["max_hp"] = enemy_group.contains("max_hp") ? enemy_group["max_hp"] : nlohmann::json(100);
				if (enemy_group.contains("animation_magnification") &&
					enemy_group["animation_magnification"].is_array() &&
					i < enemy_group["animation_magnification"].size()) {
					enemy_piece["animation_magnification"] = enemy_group["animation_magnification"][i];
				}
				enemy_piece["animation_frame_delta"] = enemy_group.contains("animation_frame_delta") ? enemy_group["animation_frame_delta"] : nlohmann::json(0.15f);
				enemy_piece["attack"] = enemy_group.contains("attack") ? enemy_group["attack"] : nlohmann::json(10);
				if (enemy_group.contains("enable_gravity")) {
					enemy_piece["enable_gravity"] = enemy_group["enable_gravity"];
				}
				Enemy* enemy = new Enemy(enemy_piece);
				enemy->set_gravity_enabled(false);
				enemy->set_velocity(Vector2(0, 0));
				LevelMgr::instance()->add_enemy(enemy);
			}
		}
	}

	auto item_root = json.find("item");
	if (item_root != json.end() && item_root->is_object()) {
		for (auto& [item_name, item_group] : item_root->items()) {
			if (!item_group.contains("pos") || !item_group["pos"].is_array()) continue;
			size_t count = item_group["pos"].size();
			for (size_t i = 0; i < count; i++) {
				nlohmann::json item_piece;
				item_piece["name"] = item_name;
				item_piece["pos"] = item_group["pos"][i];
				item_piece["is_block"] = item_group.contains("is_block") ? item_group["is_block"] : nlohmann::json(false);
				item_piece["block_box_size"] = item_group.contains("block_box_size") ? item_group["block_box_size"] : nlohmann::json::array({ 0.0, 0.0 });
				if (item_group.contains("animation_magnification") &&
					item_group["animation_magnification"].is_array() &&
					i < item_group["animation_magnification"].size()) {
					item_piece["animation_magnification"] = item_group["animation_magnification"][i];
				}
				item_piece["animation_frame_delta"] = item_group.contains("animation_frame_delta") ? item_group["animation_frame_delta"] : nlohmann::json(0.1f);
				LevelMgr::instance()->add_item(new Item(item_piece));
			}
		}
	}

	if (json.contains("meta") && json["meta"].is_object()) {
		const auto& meta = json["meta"];
		if (meta.contains("spawn") && meta["spawn"].is_array() && meta["spawn"].size() >= 2) {
			meta_spawn = Vector2(meta["spawn"][0].get<float>(), meta["spawn"][1].get<float>());
		}
		if (meta.contains("bounds") && meta["bounds"].is_array() && meta["bounds"].size() >= 4) {
			meta_bounds.min_x = meta["bounds"][0].get<float>();
			meta_bounds.min_y = meta["bounds"][1].get<float>();
			meta_bounds.max_x = meta["bounds"][2].get<float>();
			meta_bounds.max_y = meta["bounds"][3].get<float>();
		}
		apply_metadata_to_level();
	}
}

bool EditScene::validate_level_json(const nlohmann::json& json, std::string& error) const {
	auto fail = [&](const std::string& msg) {
		error = msg;
		return false;
	};
	if (!json.contains("enemy") || !json["enemy"].is_object()) return fail(u8"缺少 enemy 对象");
	if (!json.contains("item") || !json["item"].is_object()) return fail(u8"缺少 item 对象");

	for (auto& [enemy_name, group] : json["enemy"].items()) {
		if (!group.contains("pos_revive") || !group["pos_revive"].is_array()) {
			return fail(u8"敌人 " + enemy_name + u8" 缺少 pos_revive");
		}
		size_t count = group["pos_revive"].size();
		if (!group.contains("animation_magnification") || !group["animation_magnification"].is_array() ||
			group["animation_magnification"].size() != count) {
			return fail(u8"敌人 " + enemy_name + u8" 的 animation_magnification 数量与 pos_revive 不一致");
		}
		for (size_t i = 0; i < count; i++) {
			const auto& pos = group["pos_revive"][i];
			if (!pos.is_array() || pos.size() < 2 || !pos[0].is_number() || !pos[1].is_number()) {
				return fail(u8"敌人 " + enemy_name + u8" 坐标非法");
			}
			float mag = group["animation_magnification"][i].is_number() ? group["animation_magnification"][i].get<float>() : 0.0f;
			if (!(mag > 0.0f)) return fail(u8"敌人 " + enemy_name + u8" 缩放必须大于 0");
		}
		if (!group.contains("max_hp") || !group["max_hp"].is_number() || group["max_hp"].get<int>() <= 0) {
			return fail(u8"敌人 " + enemy_name + u8" 生命上限必须大于 0");
		}
		if (!group.contains("attack") || !group["attack"].is_number() || group["attack"].get<int>() < 0) {
			return fail(u8"敌人 " + enemy_name + u8" 攻击力不能为负");
		}
		auto check_size = [&](const char* key) {
			if (!group.contains(key) || !group[key].is_array() || group[key].size() < 2 ||
				!group[key][0].is_number() || !group[key][1].is_number()) return false;
			return group[key][0].get<float>() > 0 && group[key][1].get<float>() > 0;
		};
		if (!check_size("hit_box_size")) return fail(u8"敌人 " + enemy_name + u8" 攻击框尺寸必须大于 0");
		if (!check_size("hurt_box_size")) return fail(u8"敌人 " + enemy_name + u8" 受击框尺寸必须大于 0");
		if (!group.contains("animation_frame_delta") || !group["animation_frame_delta"].is_number() ||
			group["animation_frame_delta"].get<float>() <= 0) {
			return fail(u8"敌人 " + enemy_name + u8" 帧间隔必须大于 0");
		}
	}

	for (auto& [item_name, group] : json["item"].items()) {
		if (!group.contains("pos") || !group["pos"].is_array()) {
			return fail(u8"物件 " + item_name + u8" 缺少 pos");
		}
		size_t count = group["pos"].size();
		if (!group.contains("animation_magnification") || !group["animation_magnification"].is_array() ||
			group["animation_magnification"].size() != count) {
			return fail(u8"物件 " + item_name + u8" 的 animation_magnification 数量与 pos 不一致");
		}
		for (size_t i = 0; i < count; i++) {
			const auto& pos = group["pos"][i];
			if (!pos.is_array() || pos.size() < 2 || !pos[0].is_number() || !pos[1].is_number()) {
				return fail(u8"物件 " + item_name + u8" 坐标非法");
			}
			float mag = group["animation_magnification"][i].is_number() ? group["animation_magnification"][i].get<float>() : 0.0f;
			if (!(mag > 0.0f)) return fail(u8"物件 " + item_name + u8" 缩放必须大于 0");
		}
		if (!group.contains("block_box_size") || !group["block_box_size"].is_array() || group["block_box_size"].size() < 2 ||
			!group["block_box_size"][0].is_number() || !group["block_box_size"][1].is_number()) {
			return fail(u8"物件 " + item_name + u8" 碰撞尺寸格式错误");
		}
		float bw = group["block_box_size"][0].get<float>();
		float bh = group["block_box_size"][1].get<float>();
		if (bw < 0 || bh < 0) return fail(u8"物件 " + item_name + u8" 碰撞尺寸不能为负");
		bool is_block = group.contains("is_block") && group["is_block"].is_boolean() ? group["is_block"].get<bool>() : false;
		if (is_block && (bw <= 0 || bh <= 0)) {
			return fail(u8"物件 " + item_name + u8" 开启碰撞时碰撞尺寸必须大于 0");
		}
		if (!group.contains("animation_frame_delta") || !group["animation_frame_delta"].is_number() ||
			group["animation_frame_delta"].get<float>() <= 0) {
			return fail(u8"物件 " + item_name + u8" 帧间隔必须大于 0");
		}
	}

	bool has_exit = false;
	for (auto& [item_name, group] : json["item"].items()) {
		if (item_name.rfind("next_level", 0) == 0 && group.contains("pos") && group["pos"].is_array() && !group["pos"].empty()) {
			has_exit = true;
			break;
		}
	}
	if (!has_exit) return fail(u8"缺少 next_level 通关出口物件");

	if (!json.contains("meta") || !json["meta"].is_object()) return fail(u8"缺少关卡元数据 meta");
	const auto& meta = json["meta"];
	if (!meta.contains("spawn") || !meta["spawn"].is_array() || meta["spawn"].size() < 2) return fail(u8"出生点格式错误");
	if (!meta.contains("bounds") || !meta["bounds"].is_array() || meta["bounds"].size() < 4) return fail(u8"关卡边界格式错误");
	if (!meta["spawn"][0].is_number() || !meta["spawn"][1].is_number()) return fail(u8"出生点必须为数字");
	for (int i = 0; i < 4; i++) {
		if (!meta["bounds"][i].is_number()) return fail(u8"关卡边界必须为数字");
	}
	float min_x = meta["bounds"][0].get<float>();
	float min_y = meta["bounds"][1].get<float>();
	float max_x = meta["bounds"][2].get<float>();
	float max_y = meta["bounds"][3].get<float>();
	if (!(max_x > min_x) || !(max_y > min_y)) return fail(u8"关卡边界必须满足 右>左 且 下>上");
	return true;
}

void EditScene::push_history() {
	undo_stack.push_back(build_level_json());
	if (undo_stack.size() > MAX_HISTORY) {
		undo_stack.pop_front();
	}
	redo_stack.clear();
}

void EditScene::undo() {
	if (undo_stack.empty()) {
		set_status(u8"没有可撤销的操作");
		return;
	}
	redo_stack.push_back(build_level_json());
	nlohmann::json state = undo_stack.back();
	undo_stack.pop_back();
	apply_level_json(state);
	set_status(u8"已撤销");
}

void EditScene::redo() {
	if (redo_stack.empty()) {
		set_status(u8"没有可重做的操作");
		return;
	}
	undo_stack.push_back(build_level_json());
	nlohmann::json state = redo_stack.back();
	redo_stack.pop_back();
	apply_level_json(state);
	set_status(u8"已重做");
}

void EditScene::enter_playtest() {
	if (!save()) return;
	GameOnScene* game_scene = static_cast<GameOnScene*>(SceneMgr::instance()->get_scene(SceneMgr::SceneType::GameOn));
	if (game_scene) {
		game_scene->set_level(edit_level);
		game_scene->set_playtest(true);
	}
	SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
}

bool EditScene::save() {
	nlohmann::json json = build_level_json();
	std::string error;
	if (!validate_level_json(json, error)) {
		SDL_Log("Level validation failed: %s", error.c_str());
		set_status(u8"保存失败: " + error);
		return false;
	}

	std::string out_file_name = "resources/level/level" + std::to_string(edit_level) + ".json";
	std::ofstream out(out_file_name);
	if (out.is_open()) {
		out << json;
		out.close();
		SDL_Log("File Save Success To %s", out_file_name.c_str());
		set_status(u8"已保存: " + out_file_name);
		return true;
	}
	SDL_Log("File Open ERROR: %s", out_file_name.c_str());
	set_status(u8"保存失败: " + out_file_name);
	return false;
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
