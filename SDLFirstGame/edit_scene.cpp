#include "edit_scene.h"
#include "level_mgr.h"
#include "scene_mgr.h"
#include "game_on_scene.h"
#include "player_ins.h"
#include "enemy_ins.h"
#include "item_ins.h"

#include <algorithm>
#include <cmath>
#include <fstream>

extern const bool DEBUG;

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

Vector2 EditScene::get_mouse_world() const {
	return window_pos + mouse_pos;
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
	is_left_button_down = false;
	is_right_button_down = false;
	marquee_active = false;
	rect_brush_mode = false;
	metadata_mode = false;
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
	LevelMgr::instance()->on_update(delta);
}

void EditScene::on_render(Camera& camera) {
	camera.set_pos(window_pos);

	// 背景
	SDL_Color bg_color{ 0,255,255,255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	// 元数据模式下绘制关卡边界与出生点
	if (metadata_mode) {
		Vector2 cam_pos = camera.get_pos();
		SDL_Rect bounds_rect{
			(int)meta_bounds.min_x,
			(int)meta_bounds.min_y,
			(int)(meta_bounds.max_x - meta_bounds.min_x),
			(int)(meta_bounds.max_y - meta_bounds.min_y)
		};
		(void)cam_pos;
		camera.draw_rect(&bounds_rect, SDL_Color{ 160, 0, 200, 255 });
		SDL_Rect spawn_rect{ (int)meta_spawn.x - 16, (int)meta_spawn.y - 32, 32, 32 };
		camera.draw_rect(&spawn_rect, SDL_Color{ 0, 160, 0, 255 });
	}

	LevelMgr::instance()->on_render(camera);

	// 框选 / 矩形批量刷预览框
	if (marquee_active) {
		float min_x = std::min(marquee_start_world.x, marquee_end_world.x);
		float max_x = std::max(marquee_start_world.x, marquee_end_world.x);
		float min_y = std::min(marquee_start_world.y, marquee_end_world.y);
		float max_y = std::max(marquee_start_world.y, marquee_end_world.y);
		SDL_Rect box{ (int)min_x, (int)min_y, (int)(max_x - min_x), (int)(max_y - min_y) };
		SDL_Color color = rect_brush_mode ? SDL_Color{ 255, 140, 0, 255 } : SDL_Color{ 30, 30, 255, 255 };
		camera.draw_rect(&box, color);
	}

	// DEBUG 碰撞箱
	if (DEBUG) {
		CollisionMgr::instance()->on_debug_render(camera);
	}

	// 编辑器 HUD
	if (ui_font) {
		Vector2 window_size = camera.get_window_size();
		Vector2 cam_pos = camera.get_pos();

		std::string line1 = u8"level" + std::to_string(edit_level)
			+ u8" | 吸附(F1): " + (snap_enabled ? u8"开" : u8"关")
			+ (rect_brush_mode ? u8" | 矩形刷中(F2退出)" : u8"")
			+ (metadata_mode ? u8" | 元数据模式(F3退出)" : u8"")
			+ u8" | 左键选择/拖动/框选 右键平移 方向键移动 +/-缩放 Del删除";
		if (ui_hint.text != line1 || ui_hint.font != ui_font) {
			ui_hint.set(line1, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 0,0,0,255 });
		}
		ui_hint.position = cam_pos + Vector2(12, window_size.y - 60);
		camera.draw_text(&ui_hint);

		std::string line2 = u8"放置: 1-9/字母=物件 小键盘0-8=敌人 | Shift+点击/拖拽=多选 | Ctrl+C/V复制粘贴 | F2矩形批量刷";
		if (ui_hint2.text != line2 || ui_hint2.font != ui_font) {
			ui_hint2.set(line2, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 0,0,0,255 });
		}
		ui_hint2.position = cam_pos + Vector2(12, window_size.y - 40);
		camera.draw_text(&ui_hint2);

		std::string line3 = u8"F3元数据 Tab切换字段 [ ]调值 | Ctrl+Z/Y撤销重做 Ctrl+S/Enter保存 | F5试玩 | F6切关卡 | F9重载 | Esc取消模式/回菜单";
		if (ui_hint3.text != line3 || ui_hint3.font != ui_font) {
			ui_hint3.set(line3, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 0,0,0,255 });
		}
		ui_hint3.position = cam_pos + Vector2(12, window_size.y - 20);
		camera.draw_text(&ui_hint3);

		// 属性 / 元数据面板
		int full_count = 0;
		std::vector<std::string> texts;
		int active = metadata_mode ? metadata_active_field : panel_active_field;
		if (metadata_mode) {
			texts.push_back(u8"关卡元数据 (F3退出, Tab字段, [ ]调值, P设出生点)");
			texts.push_back(u8"出生点 X: " + std::to_string((int)meta_spawn.x));
			texts.push_back(u8"出生点 Y: " + std::to_string((int)meta_spawn.y));
			texts.push_back(u8"边界 左: " + std::to_string((int)meta_bounds.min_x));
			texts.push_back(u8"边界 上: " + std::to_string((int)meta_bounds.min_y));
			texts.push_back(u8"边界 右: " + std::to_string((int)meta_bounds.max_x));
			texts.push_back(u8"边界 下: " + std::to_string((int)meta_bounds.max_y));
		}
		else if (!selected_enemies.empty()) {
			Enemy* e = primary_enemy();
			texts.push_back(u8"属性: " + e->get_name() + u8" x" + std::to_string(selected_enemies.size())
				+ u8" (Tab字段, [ ]调整)");
			texts.push_back(u8"生命上限: " + std::to_string(e->get_max_hp()));
			texts.push_back(u8"攻击力: " + std::to_string(e->get_damagge()));
			texts.push_back(u8"缩放: " + std::to_string(e->get_magnification()).substr(0, 4));
			texts.push_back(u8"碰撞宽: " + std::to_string((int)e->get_hurt_box()->get_size().x));
			texts.push_back(u8"碰撞高: " + std::to_string((int)e->get_hurt_box()->get_size().y));
			texts.push_back(std::string(u8"重力: ") + (e->get_saved_gravity_enabled() ? u8"开" : u8"关"));
		}
		else if (!selected_items.empty()) {
			Item* i = primary_item();
			texts.push_back(u8"属性: " + i->get_name() + u8" x" + std::to_string(selected_items.size())
				+ u8" (Tab字段, [ ]调整)");
			texts.push_back(u8"缩放: " + std::to_string(i->get_magnification()).substr(0, 4));
			texts.push_back(std::string(u8"碰撞: ") + (i->get_is_block() ? u8"开" : u8"关"));
			texts.push_back(u8"碰撞宽: " + std::to_string((int)i->get_block_box_size().x));
			texts.push_back(u8"碰撞高: " + std::to_string((int)i->get_block_box_size().y));
		}

		if (!texts.empty() && ui_font) {
			float panel_w = 370.0f;
			float line_h = 20.0f;
			float panel_h = texts.size() * line_h + 16.0f;
			float panel_x = window_size.x - panel_w - 10.0f;
			float panel_y = 26.0f;
			SDL_Rect bg{ (int)(cam_pos.x + panel_x), (int)(cam_pos.y + panel_y), (int)panel_w, (int)panel_h };
			camera.fill_rect(&bg, SDL_Color{ 255, 255, 255, 190 });
			for (size_t i = 0; i < texts.size() && i < 10; i++) {
				bool is_active = (i > 0 && (int)i - 1 == active);
				SDL_Color color = is_active ? SDL_Color{ 200, 0, 0, 255 } : SDL_Color{ 0, 0, 0, 255 };
				if (i == 0) color = SDL_Color{ 0, 0, 180, 255 };
				set_panel_text(panel_lines[i], texts[i], cam_pos + Vector2(panel_x + 8, panel_y + 8 + i * line_h), color);
				camera.draw_text(&panel_lines[i]);
			}
			full_count = (int)texts.size();
		}
		(void)full_count;

		if (status_timer > 0 && !status_message.empty()) {
			if (ui_status.text != status_message || ui_status.font != ui_font) {
				ui_status.set(status_message, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 160,0,0,255 });
			}
			ui_status.position = cam_pos + Vector2(12, 18);
			camera.draw_text(&ui_status);
		}
	}
}

void EditScene::on_input(const SDL_Event& msg) {
	if (msg.type == SDL_WINDOWEVENT) {
		if (msg.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
			msg.window.event == SDL_WINDOWEVENT_HIDDEN) {
			is_left_button_down = false;
			is_right_button_down = false;
			is_dragging = false;
			drag_snapshot_taken = false;
			marquee_active = false;
		}
		return;
	}

	if (msg.type == SDL_MOUSEMOTION) {
		mouse_pos = Vector2(msg.motion.x, msg.motion.y);
		Vector2 mouse_motion = Vector2(msg.motion.xrel, msg.motion.yrel);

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
		// 右键拖动平移视图
		if (is_right_button_down) {
			window_pos -= mouse_motion;
		}
		return;
	}

	if (msg.type == SDL_MOUSEBUTTONDOWN) {
		if (msg.button.button == SDL_BUTTON_LEFT) {
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			// 点击属性面板区域时不触发场景选择/放置
			bool panel_shown = metadata_mode || has_selection();
			if (panel_shown && msg.button.x >= 1280 - 380 && msg.button.y >= 25 && msg.button.y <= 310) {
				return;
			}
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
			is_right_button_down = true;
			mouse_pos = Vector2(msg.button.x, msg.button.y);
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
	{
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
		return;
	}
	case SDLK_F3:
		metadata_mode = !metadata_mode;
		metadata_active_field = 0;
		if (metadata_mode) {
			rect_brush_mode = false;
			set_status(u8"元数据模式：Tab切换字段，[ ]调整，P设出生点为鼠标，F3退出");
		}
		else {
			set_status(u8"已退出元数据模式");
		}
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
