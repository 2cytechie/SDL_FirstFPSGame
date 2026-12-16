#include "edit_scene.h"
#include "level_mgr.h"
#include "scene_mgr.h"
#include "game_on_scene.h"
#include "player_ins.h"
#include "enemy_ins.h"
#include "item_ins.h"

#include <cmath>
#include <fstream>

extern const bool DEBUG;

bool EditScene::mouse_in_box(CollisionBox* box) {
	Vector2 box_pos = box->get_pos() - window_pos;
	Vector2 box_size = box->get_size();
	return mouse_pos.x >= box_pos.x - box_size.x / 2 && mouse_pos.x <= box_pos.x + box_size.x / 2 &&
		mouse_pos.y >= box_pos.y - box_size.y / 2 && mouse_pos.y <= box_pos.y + box_size.y / 2;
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

void EditScene::clear_selection() {
	selected_enemy = nullptr;
	selected_item = nullptr;
	is_dragging = false;
	drag_snapshot_taken = false;
}

void EditScene::set_status(const std::string& msg) {
	status_message = msg;
	status_timer = 2.5f;
}

void EditScene::on_enter() {
	// 每次进入都重置视图与编辑状态
	window_pos = Vector2(0, 0);
	mouse_pos = Vector2(0, 0);
	is_left_button_down = false;
	is_right_button_down = false;
	clear_selection();
	undo_stack.clear();
	redo_stack.clear();
	status_message.clear();
	status_timer = 0;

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
	clear_selection();
}

void EditScene::on_exit() {
	LevelMgr::instance()->destory();
	clear_selection();
	undo_stack.clear();
	redo_stack.clear();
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

	LevelMgr::instance()->on_render(camera);

	// DEBUG 碰撞箱
	if (DEBUG) {
		CollisionMgr::instance()->on_debug_render(camera);
	}

	// 编辑器 HUD
	if (ui_font) {
		Vector2 window_size = camera.get_window_size();

		std::string line1 = u8"level" + std::to_string(edit_level)
			+ u8" | 吸附(F1): " + (snap_enabled ? u8"开" : u8"关")
			+ u8" | 左键选择/拖动 右键平移 方向键移动 +/-缩放 Del删除";
		if (ui_hint.text != line1 || ui_hint.font != ui_font) {
			ui_hint.set(line1, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 0,0,0,255 });
		}
		ui_hint.position = window_pos + Vector2(12, window_size.y - 40);
		camera.draw_text(&ui_hint);

		std::string line2 = u8"放置: 1-9/字母=物件 小键盘0-8=敌人 | Ctrl+Z/Y撤销重做 | Ctrl+S/Enter保存 | F5试玩 | F6切关卡 | F9重载 | Esc回菜单";
		if (ui_hint2.text != line2 || ui_hint2.font != ui_font) {
			ui_hint2.set(line2, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 0,0,0,255 });
		}
		ui_hint2.position = window_pos + Vector2(12, window_size.y - 20);
		camera.draw_text(&ui_hint2);

		if (status_timer > 0 && !status_message.empty()) {
			if (ui_status.text != status_message || ui_status.font != ui_font) {
				ui_status.set(status_message, ui_font, Vector2(0, 0), Text::TextType::Left, SDL_Color{ 160,0,0,255 });
			}
			ui_status.position = window_pos + Vector2(12, 18);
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
		}
		return;
	}

	if (msg.type == SDL_MOUSEMOTION) {
		mouse_pos = Vector2(msg.motion.x, msg.motion.y);
		Vector2 mouse_motion = Vector2(msg.motion.xrel, msg.motion.yrel);

		if (is_left_button_down && is_dragging && (selected_enemy || selected_item)) {
			if (mouse_motion.x != 0 || mouse_motion.y != 0) {
				if (!drag_snapshot_taken) {
					push_history();
					drag_snapshot_taken = true;
				}
				Vector2 desired = get_mouse_world() - drag_offset;
				if (snap_enabled) desired = snap_pos(desired);
				if (selected_enemy) {
					selected_enemy->set_pos(desired);
				}
				else if (selected_item) {
					selected_item->set_pos(desired);
				}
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
			is_left_button_down = true;
			mouse_pos = Vector2(msg.button.x, msg.button.y);
			select_at();
			if (selected_enemy || selected_item) {
				Vector2 obj_pos = selected_enemy ? selected_enemy->get_pos() : selected_item->get_pos();
				drag_offset = get_mouse_world() - obj_pos;
				is_dragging = true;
				drag_snapshot_taken = false;
			}
			else {
				is_dragging = false;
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
			is_left_button_down = false;
			is_dragging = false;
			drag_snapshot_taken = false;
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
		default:
			return;
		}
	}

	switch (sym) {
	case SDLK_ESCAPE:
		save();
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
		return;
	case SDLK_F1:
		snap_enabled = !snap_enabled;
		set_status(snap_enabled ? u8"网格吸附: 开" : u8"网格吸附: 关");
		return;
	case SDLK_F5:
		enter_playtest();
		return;
	case SDLK_F6:
		save();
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

		if (selected_enemy || selected_item) {
			push_history();
			float step = snap_enabled ? GRID_SIZE : 4.0f;
			Vector2 target = (selected_enemy ? selected_enemy->get_pos() : selected_item->get_pos()) + move_axis * step;
			if (snap_enabled) target = snap_pos(target);
			if (selected_enemy) selected_enemy->set_pos(target);
			else selected_item->set_pos(target);
		}
		return;
	}
	default:
		break;
	}

	// 放置物件 / 敌人：以鼠标当前位置落点
	Vector2 place_pos = get_mouse_world();
	if (snap_enabled) place_pos = snap_pos(place_pos);

	auto place_item = [&](Item* item) {
		if (!item) return;
		push_history();
		LevelMgr::instance()->add_item(item);
		clear_selection();
		selected_item = item;
		set_status(u8"已放置物件: " + item->get_name());
	};
	auto place_enemy = [&](Enemy* enemy) {
		if (!enemy) return;
		push_history();
		enemy->set_gravity_enabled(false);
		enemy->set_velocity(Vector2(0, 0));
		LevelMgr::instance()->add_enemy(enemy);
		clear_selection();
		selected_enemy = enemy;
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
	case SDLK_q:	item_name = "lemongrasses";				break;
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

void EditScene::select_at() {
	clear_selection();
	// 后绘制的物体在上层，优先选中列表末尾的元素
	auto enemies = LevelMgr::instance()->get_enemy_list();
	for (auto it = enemies.rbegin(); it != enemies.rend(); ++it) {
		if (*it && mouse_in_box((*it)->get_block_box())) {
			selected_enemy = *it;
			if (DEBUG) SDL_Log("Selected Enemy");
			return;
		}
	}
	auto items = LevelMgr::instance()->get_item_list();
	for (auto it = items.rbegin(); it != items.rend(); ++it) {
		if (*it && mouse_in_box((*it)->get_block_box())) {
			selected_item = *it;
			if (DEBUG) SDL_Log("Selected Item");
			return;
		}
	}
}

void EditScene::delete_selected() {
	if (selected_enemy) {
		push_history();
		Enemy* enemy = selected_enemy;
		selected_enemy = nullptr;
		std::string enemy_name = enemy->get_name();
		LevelMgr::instance()->remove_enemy(enemy);
		set_status(u8"已删除敌人: " + enemy_name);
	}
	else if (selected_item) {
		push_history();
		Item* item = selected_item;
		selected_item = nullptr;
		std::string item_name = item->get_name();
		LevelMgr::instance()->destory_item(item);
		set_status(u8"已删除物件: " + item_name);
	}
	else {
		set_status(u8"请先选中要删除的元素");
	}
}

void EditScene::scale_selected(float delta) {
	if (selected_enemy) {
		push_history();
		selected_enemy->plus_magnification(delta);
		set_status(u8"缩放: " + std::to_string(selected_enemy->get_magnification()));
	}
	else if (selected_item) {
		push_history();
		selected_item->plus_magnification(delta);
		set_status(u8"缩放: " + std::to_string(selected_item->get_magnification()));
	}
}

nlohmann::json EditScene::build_level_json() const {
	nlohmann::json json;
	json["enemy"] = nlohmann::json::object();
	json["item"] = nlohmann::json::object();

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
	}

	return json;
}

void EditScene::apply_level_json(const nlohmann::json& json) {
	LevelMgr::instance()->clear_objects();
	clear_selection();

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
	save();
	GameOnScene* game_scene = static_cast<GameOnScene*>(SceneMgr::instance()->get_scene(SceneMgr::SceneType::GameOn));
	if (game_scene) {
		game_scene->set_level(edit_level);
		game_scene->set_playtest(true);
	}
	SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
}

void EditScene::save() {
	nlohmann::json json = build_level_json();

	std::string out_file_name = "resources/level/level" + std::to_string(edit_level) + ".json";
	std::ofstream out(out_file_name);
	if (out.is_open()) {
		out << json;
		out.close();
		SDL_Log("File Save Success To %s", out_file_name.c_str());
		set_status(u8"已保存: " + out_file_name);
	}
	else {
		SDL_Log("File Open ERROR: %s", out_file_name.c_str());
		set_status(u8"保存失败: " + out_file_name);
	}
}
