#include "level_mgr.h"
#include "level1.h"
#include "level2.h"
#include "level3.h"
#include "level4.h"
#include "player_ins.h"
#include "particle_mgr.h"
#include "boss.h"
#include "res_mgr.h"
#include "game_config.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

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

	clear_heal_drops();
	clear_pickups();
	boss = nullptr;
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
	if (hud_font) {
		TTF_CloseFont(hud_font);
		hud_font = nullptr;
	}
	ParticleMgr::instance()->clear();
}

void LevelMgr::record_player_damage(int amount) {
	if (amount <= 0) return;
	damage_taken += amount;
	hits_taken++;
}

void LevelMgr::clear_pickups() {
	for (auto& pickup : pickups) {
		delete pickup.animation;
	}
	pickups.clear();
}

void LevelMgr::spawn_level_pickups(int n) {
	const GameConfig& cfg = GameConfig::instance();
	const std::vector<float>& list = cfg.get_level_pickups(n);
	for (size_t i = 0; i + 2 < list.size(); i += 3) {
		int type = (int)std::lround(list[i]);
		if (type < 0 || type >= (int)cfg.pickup_assets.size()) continue;
		if (type >= (int)cfg.pickup_tints.size() || cfg.pickup_tints[type].size() < 3) continue;
		const std::string& asset = cfg.pickup_assets[type];
		Animation* anim = ResMgr::instance()->copy_animation(asset);
		if (!anim) continue;
		float mag = (type < (int)cfg.pickup_magnifications.size()) ? cfg.pickup_magnifications[type] : 1.5f;
		if (mag < 0.1f) mag = 1.5f;
		anim->set_size(mag);
		Vector2 pos{ list[i + 1], list[i + 2] };
		anim->set_pos(pos);
		anim->reset();

		const auto& rgb = cfg.pickup_tints[type];
		Pickup pickup;
		pickup.type = type;
		pickup.pos = pos;
		pickup.age = 0.0f;
		pickup.tint = SDL_Color{
			(Uint8)std::max(0, std::min(255, rgb[0])),
			(Uint8)std::max(0, std::min(255, rgb[1])),
			(Uint8)std::max(0, std::min(255, rgb[2])),
			255
		};
		pickup.animation = anim;
		pickups.push_back(pickup);
	}
}

void LevelMgr::update_pickups(float delta) {
	const GameConfig& cfg = GameConfig::instance();
	float radius = std::max(1.0f, cfg.pickup_radius);
	for (size_t i = 0; i < pickups.size();) {
		Pickup& pickup = pickups[i];
		pickup.age += delta;
		if (pickup.animation) {
			pickup.animation->on_update(delta);
			float bob = std::sin(pickup.age * 3.0f) * 4.0f;
			pickup.animation->set_pos(Vector2(pickup.pos.x, pickup.pos.y + bob));
		}
		bool remove = false;
		if (player && player->get_hp() > 0) {
			Vector2 diff = player->get_pos() - pickup.pos;
			if (diff.length() <= radius) {
				player->apply_pickup(pickup.type);
				ResMgr::instance()->play_sfx("ui_confirm");
				remove = true;
			}
		}
		if (remove) {
			delete pickup.animation;
			pickups.erase(pickups.begin() + (long)i);
		}
		else {
			++i;
		}
	}
}

void LevelMgr::render_pickups(Camera& camera) {
	for (auto& pickup : pickups) {
		if (!pickup.animation) continue;
		pickup.animation->on_render_tinted(camera, true, pickup.tint);
	}
}

void LevelMgr::clear_heal_drops() {
	for (auto& drop : heal_drops) {
		delete drop.animation;
	}
	heal_drops.clear();
}

void LevelMgr::spawn_heal_drop(const Vector2& pos) {
	const GameConfig& cfg = GameConfig::instance();
	if (cfg.drop_heal_amount <= 0 || cfg.drop_heal_lifetime <= 0.0f) return;

	int max_active = std::max(1, cfg.drop_heal_max_active);
	// 同屏上限：超限时淘汰最早生成的掉落，避免刷屏
	while ((int)heal_drops.size() >= max_active) {
		delete heal_drops.front().animation;
		heal_drops.erase(heal_drops.begin());
	}

	Animation* anim = ResMgr::instance()->copy_animation(cfg.drop_heal_asset);
	if (!anim) return;
	float mag = cfg.drop_heal_magnification > 0.1f ? cfg.drop_heal_magnification : 1.0f;
	anim->set_size(mag);
	anim->set_pos(pos);
	anim->reset();

	HealDrop drop;
	drop.pos = pos;
	drop.heal = cfg.drop_heal_amount;
	drop.age = 0.0f;
	drop.lifetime = cfg.drop_heal_lifetime;
	drop.animation = anim;
	heal_drops.push_back(drop);
}

void LevelMgr::update_heal_drops(float delta) {
	const GameConfig& cfg = GameConfig::instance();
	float radius = std::max(1.0f, cfg.drop_heal_pickup_radius);
	for (size_t i = 0; i < heal_drops.size();) {
		HealDrop& drop = heal_drops[i];
		drop.age += delta;
		if (drop.animation) {
			drop.animation->set_pos(drop.pos);
			drop.animation->on_update(delta);
		}
		bool remove = drop.age >= drop.lifetime;
		if (!remove && player && player->get_hp() < player->get_max_hp()) {
			Vector2 diff = player->get_pos() - drop.pos;
			if (diff.length() <= radius) {
				player->hp_returning(drop.heal);
				ResMgr::instance()->play_sfx("ui_confirm");
				remove = true;
			}
		}
		if (remove) {
			delete drop.animation;
			heal_drops.erase(heal_drops.begin() + (long)i);
		}
		else {
			++i;
		}
	}
}

void LevelMgr::render_heal_drops(Camera& camera) {
	for (auto& drop : heal_drops) {
		if (!drop.animation) continue;
		drop.animation->set_pos(drop.pos);
		drop.animation->on_render(camera, true);
	}
}

void LevelMgr::spawn_boss() {
	if (boss) return;
	const GameConfig& cfg = GameConfig::instance();
	Vector2 spawn_pos = cfg.boss_spawn.size() >= 2
		? Vector2(cfg.boss_spawn[0], cfg.boss_spawn[1])
		: Vector2(15900.0f, -646.0f);
	boss = new Boss(spawn_pos);
	enemy_list.push_back(boss);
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

	bool was_boss = enemy->is_boss();
	bool has_gravity = enemy->is_gravity_enabled();
	Vector2 death_pos = enemy->get_pos();
	const GameConfig& cfg = GameConfig::instance();

	if (was_boss) {
		// Boss 击败：解除出口封锁并直接进入通关结算（不参与全图死亡增益）
		boss = nullptr;
		is_win = true;
		show_level_name = false;
		if (cfg.boss_drop_guaranteed) {
			spawn_heal_drop(death_pos);
		}
	}
	else {
		// 死亡触发关卡事件：先结算 Buff，再删除对象，避免访问已释放的敌人
		if (current_level) {
			current_level->death_buff();
		}
		// 普通敌人按概率掉落回血物（替换原固定击杀回血）
		if (cfg.drop_heal_chance > 0.0f && (float)rand() / (float)RAND_MAX < cfg.drop_heal_chance) {
			Vector2 drop_pos = death_pos;
			if (!has_gravity && player) {
				// 空中敌人掉落到玩家高度，保证可拾取
				drop_pos.y = player->get_pos().y;
			}
			spawn_heal_drop(drop_pos);
		}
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
	level_kills++;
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

	const GameConfig& cfg = GameConfig::instance();
	current_level_number = n;
	level_kills = 0;
	if (!hud_font) {
		hud_font = TTF_OpenFont("resources/IPix.ttf", 15);
	}

	// 正式游戏按配置倍率缩放敌人基线数值；编辑器保持 JSON 基线
	if (!edit_mode) {
		float hp_mult = cfg.get_level_enemy_hp_mult(n);
		float atk_mult = cfg.get_level_enemy_attack_mult(n);
		for (Enemy* enemy : enemy_list) {
			if (enemy) enemy->apply_difficulty(hp_mult, atk_mult);
		}
	}

	// 玩家过关成长：按关卡配置重算相对基础值，死亡重试不会重复叠加
	if (player) {
		player->apply_level_growth(edit_mode ? 0 : n);
		player->reset();
		// 应用关卡元数据中的出生点
		if (current_level) {
			player->set_pos(current_level->get_spawn_point());
		}
		if (DEBUG) {
			SDL_Log("player level growth: hp=%d attack=%d", player->get_max_hp(), player->get_damagge());
		}
	}

	// 第 4 关末尾生成多阶段 Boss（带开关，编辑器不生成）
	if (!edit_mode && cfg.boss_enabled && n == cfg.boss_level) {
		spawn_boss();
	}

	// 关卡可拾取临时增益（编辑器不生成）
	if (!edit_mode) {
		spawn_level_pickups(n);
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
	clear_heal_drops();
	clear_pickups();
	boss = nullptr;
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
		if (!a || a->get_hp() <= 0 || a->is_boss()) continue;
		Vector2 a_size = a->get_hurt_box()->get_size();
		for (size_t j = i + 1; j < enemy_list.size(); j++) {
			Enemy* b = enemy_list[j];
			if (!b || b->get_hp() <= 0 || b->is_boss()) continue;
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
				// Boss 存活时封锁出口，必须击败 Boss 才能过关
				if (boss) continue;
				// 关卡目标：达到配置要求的击杀数后才允许通关
				const GameConfig& cfg = GameConfig::instance();
				if (level_kills < cfg.get_level_required_kills(current_level_number)) continue;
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
		update_heal_drops(delta);
		update_pickups(delta);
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
		render_pickups(camera);
		render_heal_drops(camera);
		for (auto enemy : enemy_list) {
			enemy->on_render(camera);
		}
		// 编辑模式不绘制玩家角色与游戏内 HUD，避免干扰编辑器视口
		if (!edit_mode) {
			if (!player) return;
			player->on_render(camera);
			render_objective_hud(camera);
		}
	}
}

void LevelMgr::render_objective_hud(Camera& camera) {
	if (!hud_font) return;
	if (SceneMgr::instance()->get_scene_type() != SceneMgr::SceneType::GameOn) return;
	const GameConfig& cfg = GameConfig::instance();
	std::string line = u8"目标: ";
	bool boss_objective = (current_level_number == cfg.boss_level && cfg.boss_enabled);
	if (boss_objective) {
		line += cfg.get_level_objective(current_level_number);
		if (boss && boss->get_phase_count() > 0) {
			line += u8"（阶段 " + std::to_string(boss->get_phase() + 1) + "/" + std::to_string(boss->get_phase_count()) + u8"）";
		}
	}
	else {
		std::string obj = cfg.get_level_objective(current_level_number);
		if (current_level_number == cfg.boss_level && !cfg.boss_enabled) {
			obj = u8"抵达右侧出口";
		}
		line += obj;
		int req = cfg.get_level_required_kills(current_level_number);
		if (req > 0) {
			line += u8"（击杀 " + std::to_string(std::min(level_kills, req)) + "/" + std::to_string(req) + u8"）";
		}
	}
	Vector2 cam = camera.get_pos() + camera.get_shake_offset();
	if (hud_objective.text != line || hud_objective.font != hud_font) {
		hud_objective.set(line.c_str(), hud_font, Vector2(0, 0), Text::TextType::Left,
			SDL_Color{ 255, 245, 210, 255 }, SDL_Color{ 20, 20, 30, 180 });
	}
	hud_objective.position = Vector2(cam.x + 16, cam.y + 18);
	camera.draw_text(&hud_objective);
}

// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
