#include "level_mgr.h"
#include "level1.h"
#include "level2.h"
#include "level3.h"
#include "level4.h"
#include "player_ins.h"
#include "particle_mgr.h"

#include <cmath>

LevelMgr::LevelMgr() = default;

LevelMgr::~LevelMgr() = default;

void LevelMgr::select_player(int select) {
	if (player) {
		delete player;
		player = nullptr;
	}
	switch (select) {
	case 0:		player = new Sprites();		break;
	case 1:		player = new Pexel();		break;
	case 2:		player = new Soldier();		break;
	case 3:		player = new Fighter();		break;
	case 4:		player = new Samurai();		break;
	case 5:		player = new Martial();		break;

	default:	SDL_Log("Creat player Error !!!");
	}
}

void LevelMgr::destory() {
	delete current_level;
	current_level = nullptr;
	level_name = nullptr;

	for (auto& enemy : enemy_list) {
		delete enemy;
	}
	for (auto& item : item_list) {
		delete item;
	}

	enemy_list.clear();
	item_list.clear();
	pending_remove_enemies.clear();
	is_win = false;
	ParticleMgr::instance()->clear();
}

void LevelMgr::queue_enemy_death(Enemy* enemy) {
	if (!enemy) return;
	if (std::find(pending_remove_enemies.begin(), pending_remove_enemies.end(), enemy) == pending_remove_enemies.end()) {
		pending_remove_enemies.push_back(enemy);
	}
}

void LevelMgr::destory_enemy(Enemy* enemy) {
	if (!enemy) return;

	if (DEBUG) {
		SDL_Log("destory enemy : %s", enemy->get_name().c_str());
	}

	// 死亡触发关卡事件：先结算 Buff，再删除对象，避免访问已释放的敌人
	if (current_level) {
		current_level->death_buff();
	}

	if (current_level) {
		current_level->remove_enemy_from_list(enemy);
	}
	auto it = std::find_if(enemy_list.begin(), enemy_list.end(),
		[enemy](Enemy* e) { return e == enemy; });
	if (it != enemy_list.end()) {
		delete* it;
		enemy_list.erase(it);
	}
	total_kills++;
}

void LevelMgr::remove_enemy(Enemy* enemy) {
	if (!enemy) return;
	if (current_level) {
		current_level->remove_enemy_from_list(enemy);
	}
	auto it = std::find_if(enemy_list.begin(), enemy_list.end(),
		[enemy](Enemy* e) { return e == enemy; });
	if (it != enemy_list.end()) {
		delete* it;
		enemy_list.erase(it);
	}
}

void LevelMgr::destory_item(Item* item) {
	if (!item) return;

	auto it = std::find_if(item_list.begin(), item_list.end(),
		[item](Item* i) { return i == item; });

	if (it != item_list.end()) {
		delete* it;
		item_list.erase(it);
	}
}

void LevelMgr::load_level(int n) {
	bool edit_mode = SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::Edit;
	timer_show_name.set_wait_time(1.5f);
	timer_show_name.set_one_shot(true);
	timer_show_name.set_on_timeout([&]() {
		show_level_name = false;
		});
	show_level_name = !edit_mode;
	if (!edit_mode) {
		timer_show_name.restart();
	}

	if (!background) {
		background = ResMgr::instance()->find_animation("background");
	}

	// 删除 new 的对象
	destory();
	hitstop_timer = 0;

	switch (n) {
	case 1: current_level = new Level1();	break;
	case 2: current_level = new Level2();	break;
	case 3: current_level = new Level3();	break;
	case 4: current_level = new Level4();	break;

	default:
		SDL_Log("level_num ERROR !!! n = %d", n);
	}

	if (!current_level) return;
	current_level->load();
	level_name = current_level->get_name();
	enemy_list = current_level->get_enemy_list();
	item_list = current_level->get_item_list();

	// 玩家增加血量和攻击力
	if (player) {
		player->reset();
		player->plus_max_hp(25);
		player->plus_attack(5);
		// 应用关卡元数据中的出生点
		if (current_level) {
			player->set_pos(current_level->get_spawn_point());
		}

		if (DEBUG) {
			SDL_Log("player plus max_hp and attack");
		}
	}
}

Vector2 LevelMgr::get_spawn_point() const {
	return current_level ? current_level->get_spawn_point() : Vector2(200.0f, 0.0f);
}

void LevelMgr::set_spawn_point(const Vector2& p) {
	if (current_level) current_level->set_spawn_point(p);
}

LevelBounds LevelMgr::get_level_bounds() const {
	return current_level ? current_level->get_bounds() : LevelBounds{};
}

void LevelMgr::set_level_bounds(const LevelBounds& b) {
	if (current_level) current_level->set_bounds(b);
}

void LevelMgr::recompute_default_bounds() {
	if (current_level) {
		current_level->compute_default_bounds();
	}
}

Player* LevelMgr::get_player() {
	return player;
}

void LevelMgr::on_input(const SDL_Event& msg) {
	if (!player) return;
	player->on_input(msg);
}

void LevelMgr::clear_objects() {
	for (auto enemy : enemy_list) {
		delete enemy;
	}
	enemy_list.clear();
	for (auto item : item_list) {
		delete item;
	}
	item_list.clear();
	pending_remove_enemies.clear();
	if (current_level) {
		current_level->clear_object_lists();
	}
	hitstop_timer = 0;
}

void LevelMgr::trigger_hit_feedback(float shake_strength, float hit_stop, float shake_duration) {
	if (active_camera) {
		active_camera->add_shake(shake_strength, shake_duration);
	}
	if (hit_stop > hitstop_timer) {
		hitstop_timer = hit_stop;
	}
}

void LevelMgr::separate_enemies() {
	if (enemy_list.size() < 2) return;
	for (size_t i = 0; i < enemy_list.size(); i++) {
		Enemy* a = enemy_list[i];
		if (!a || a->get_hp() <= 0) continue;
		Vector2 a_size = a->get_hurt_box()->get_size();
		for (size_t j = i + 1; j < enemy_list.size(); j++) {
			Enemy* b = enemy_list[j];
			if (!b || b->get_hp() <= 0) continue;
			Vector2 a_pos = a->get_pos();
			Vector2 b_pos = b->get_pos();
			if (std::abs(a_pos.y - b_pos.y) > 80.0f) continue;

			Vector2 b_size = b->get_hurt_box()->get_size();
			float min_dist = (a_size.x + b_size.x) * 0.5f * 0.85f;
			float dx = b_pos.x - a_pos.x;
			float abs_dx = std::abs(dx);
			if (abs_dx >= min_dist) continue;

			float sign = dx > 0 ? 1.0f : (dx < 0 ? -1.0f : ((i + j) % 2 == 0 ? 1.0f : -1.0f));
			float push = (min_dist - abs_dx) * 0.5f;
			if (push > 2.0f) push = 2.0f;
			a->set_pos(Vector2(a_pos.x - sign * push, a_pos.y));
			b->set_pos(Vector2(b_pos.x + sign * push, b_pos.y));
		}
	}
}

void LevelMgr::on_update(float delta) {
	timer_show_name.on_update(delta);

	if (hitstop_timer > 0) {
		hitstop_timer -= delta;
		if (hitstop_timer < 0) hitstop_timer = 0;
		return;
	}

	if (SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::GameOn) {
		run_time += delta;
	}

	bool edit_mode = SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::Edit;
	for (auto item : item_list) {
		item->on_update(delta);
		if (!edit_mode && item->get_name().substr(0, 10) == "next_level") {
			if (!player) return;
			Vector2 dis = player->get_pos() - item->get_pos();
			if (dis.length() < 500 && dis.x < 10) {
				is_win = true;
				show_level_name = true;
				break;
			}
		}
	}
	// 使用列表副本遍历，敌人可能在 on_update 中死亡并从列表中移除
	auto enemies_snapshot = enemy_list;
	for (auto enemy : enemies_snapshot) {
		if (std::find(enemy_list.begin(), enemy_list.end(), enemy) == enemy_list.end()) continue;
		enemy->on_update(delta);
	}
	// 处理本帧死亡待移除的敌人，避免在状态机回调执行过程中析构对象
	if (!pending_remove_enemies.empty()) {
		auto dead_list = pending_remove_enemies;
		pending_remove_enemies.clear();
		for (Enemy* enemy : dead_list) {
			if (std::find(enemy_list.begin(), enemy_list.end(), enemy) != enemy_list.end()) {
				destory_enemy(enemy);
			}
		}
	}
	if (!edit_mode) {
		separate_enemies();
	}
	if (!player) return;
	player->on_update(delta);
}
void LevelMgr::on_render(Camera& camera) {
	active_camera = &camera;
	bool edit_mode = SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::Edit;
	// 设置摄像机跟随（编辑模式由编辑器自行控制视图）
	if (!edit_mode && player) {
		if (current_level) {
			LevelBounds b = current_level->get_bounds();
			camera.set_bounds(b.min_x, b.min_y, b.max_x, b.max_y);
		}
		else {
			camera.clear_bounds();
		}
		Vector2 player_pos = player->get_pos();
		bool is_facing_right = player->facing_right();
		camera.follow_pos(player_pos, is_facing_right);
	}
	else {
		camera.clear_bounds();
	}
	if (show_level_name) {
		camera.reset();
		if (background) {
			background->on_render(camera);
		}
		if (level_name) {
			camera.draw_text(level_name);
		}
	}
	else {
		for (auto item : item_list) {
			item->on_render(camera);
		}
		for (auto enemy : enemy_list) {
			enemy->on_render(camera);
		}
		if (!player) return;
		player->on_render(camera);
	}
}

