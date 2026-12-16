#include "enemy.h"
#include "res_mgr.h"
#include "enemy_state_node.h"
#include "level_mgr.h"
#include "collision_mgr.h"
#include "game_config.h"

#include <algorithm>

Enemy::Enemy(Vector2 revive_pos) {
	pos_revive = revive_pos;
	pos = revive_pos;

	hit_box->set_layer_src(CollisionLayer::None);
	hit_box->set_layer_dst(CollisionLayer::Player);

	hurt_box->set_layer_src(CollisionLayer::Enemy);
	hurt_box->set_layer_dst(CollisionLayer::None);

	hit_box->set_enabled(false);

	hurt_box->set_on_collide([&](const CollisionBox* box) {
		decrease_hp(box->get_damage());
		});

	timer_attack_cd.set_wait_time(CD_ATTACK);
	timer_attack_cd.set_one_shot(true);
	timer_attack_cd.set_on_timeout([&]() {
		is_attack_cd_comp = true;
		hit_box->set_enabled(false);
		});

	timer_render_hp.set_wait_time(5.0f);
	timer_render_hp.set_one_shot(true);
	timer_render_hp.set_on_timeout([&]() {
		is_render_hp = false;
		});

	state_machine.register_state(this, "Attack", new EnemyAttackState());
	state_machine.register_state(this, "Death", new EnemyDeathState());
	state_machine.register_state(this, "Idle", new EnemyIdleState());
	state_machine.register_state(this, "TakeHit", new EnemyTakeHitState());
	state_machine.register_state(this, "Walk", new EnemyWalkState());
	state_machine.register_state(this, "Pursuit", new EnemyPursuitState());
	state_machine.register_state(this, "Return", new EnemyReturnState());

	state_machine.set_entry("Idle");
}

Enemy::Enemy(nlohmann::json& json) {
	if (json.contains("name")) {
		name = json["name"].get<std::string>();
	}
	else {
		name = "unknown_enemy";
		SDL_Log("Enemy name ERROR");
	}
	if (json.contains("pos_revive")) {
		pos_revive = Vector2(json["pos_revive"][0].get<float>(), json["pos_revive"][1].get<float>());
	}
	else {
		pos_revive = Vector2(0.0f, 0.0f);
		SDL_Log("Enemy pos_revive ERROR : name = %s",name.c_str());
	}
	if (json.contains("max_hp")) {
		max_hp = json["max_hp"].get<int>();
	}
	else {
		max_hp = 100;
		SDL_Log("Enemy max_hp ERROR : name = %s", name.c_str());
	}
	if (json.contains("attack")) {
		Character::attack = json["attack"].get<int>();
	}
	else {
		Character::attack = 10;
		SDL_Log("Enemy attack ERROR : name = %s", name.c_str());
	}
	if (json.contains("animation_magnification")) {
		animation_magnification = json["animation_magnification"].get<float>();
	}
	else {
		animation_magnification = 1.0f;
		SDL_Log("Enemy animation_magnification ERROR : name = %s", name.c_str());
	}
	if (json.contains("animation_frame_delta")) {
		animation_frame_delta = json["animation_frame_delta"].get<float>();
	}
	else {
		animation_frame_delta = 0.1f;
		SDL_Log("Enemy animation_frame_delta ERROR : name = %s", name.c_str());
	}
	if (json.contains("hit_box_size")) {
		hit_box->set_size(Vector2(json["hit_box_size"][0].get<float>(), json["hit_box_size"][1].get<float>()));
	}
	else {
		hit_box->set_size(Vector2(0.0f, 0.0f));
		SDL_Log("Enemy hit_box_size ERROR : name = %s", name.c_str());
	}
	if (json.contains("hurt_box_size")) {
		hurt_box->set_size(Vector2(json["hurt_box_size"][0].get<float>(), json["hurt_box_size"][1].get<float>()));
	}
	else {
		hurt_box->set_size(Vector2(0.0f, 0.0f));
		SDL_Log("Enemy hurt_box_size ERROR : name = %s", name.c_str());
	}
	if (json.contains("enable_gravity")) {
		enable_gravity = json["enable_gravity"];
	}
	else {
		enable_gravity = true;
	}

	init();
}


Enemy::~Enemy() = default;

void Enemy::init() {
	pos = pos_revive;
	hp = max_hp;
	saved_gravity_enabled = enable_gravity;

	hit_box->set_layer_src(CollisionLayer::None);
	hit_box->set_layer_dst(CollisionLayer::Player);

	hurt_box->set_layer_src(CollisionLayer::Enemy);
	hurt_box->set_layer_dst(CollisionLayer::None);

	hit_box->set_enabled(false);
	hit_box->set_damage(Character::attack);

	hurt_box->set_on_collide([&](const CollisionBox* box) {
		decrease_hp(box->get_damage());
		});

	block_box->set_size(hurt_box->get_size());

	timer_attack_cd.set_wait_time(CD_ATTACK);
	timer_attack_cd.set_one_shot(true);
	timer_attack_cd.set_on_timeout([&]() {
		is_attack_cd_comp = true;
		hit_box->set_enabled(false);
		});

	timer_render_hp.set_wait_time(10.0f);
	timer_render_hp.set_one_shot(true);
	timer_render_hp.set_on_timeout([&]() {
		is_render_hp = false;
		});

	animation_pool["Attack"] = ResMgr::instance()->copy_animation(name + "_Attack");
	animation_pool["Death"] = ResMgr::instance()->copy_animation(name + "_Death");
	animation_pool["Idle"] = ResMgr::instance()->copy_animation(name + "_Idle");
	animation_pool["Run"] = ResMgr::instance()->copy_animation(name + "_Run");
	animation_pool["TakeHit"] = ResMgr::instance()->copy_animation(name + "_TakeHit");

	state_machine.register_state(this, "Attack", new EnemyAttackState());
	state_machine.register_state(this, "Death", new EnemyDeathState());
	state_machine.register_state(this, "Idle", new EnemyIdleState());
	state_machine.register_state(this, "TakeHit", new EnemyTakeHitState());
	state_machine.register_state(this, "Walk", new EnemyWalkState());
	state_machine.register_state(this, "Pursuit", new EnemyPursuitState());
	state_machine.register_state(this, "Return", new EnemyReturnState());

	state_machine.set_entry("Idle");
}

void Enemy::on_update(float delta) {
	state_machine.on_update(delta);
	timer_render_hp.on_update(delta);

	Character::on_update(delta);
}

void Enemy::on_render(Camera& camera) {
	Character::on_render(camera);
	
	if (is_render_hp) {
		// 绘制血条
		SDL_Color color_rect = { 200,0,0,255 };
		SDL_Color color_hp = { 255,0,0,255 };

		Vector2 size = hurt_box->get_size();
		SDL_Rect rect_rect = {
			pos.x - max_hp / 2,
			pos.y - size.y - 20,
			max_hp,
			10
		};
		SDL_Rect rect_hp = {
			pos.x - max_hp / 2,
			pos.y - size.y - 20,
			hp > 0 ? hp : 0,
			10
		};
		camera.draw_rect(&rect_rect, color_rect);
		camera.fill_rect(&rect_hp, color_hp);
	}
}

void Enemy::switch_state(const std::string& id) {
	state_machine.switch_state(id);
}

void Enemy::on_hurt() {
	// 是否绘制血条
	is_render_hp = true;
	timer_render_hp.restart();

	// 注意：Character::decrease_hp 只在未处于无敌状态时调用本函数
	is_attacking = false;
	is_attack_cd_comp = true;
	hit_box->set_enabled(false);

	const GameConfig& cfg = GameConfig::instance();
	if (hp > 0) {
		// 被击退
		if (Player* player = LevelMgr::instance()->get_player()) {
			float dir = (pos.x >= player->get_pos().x) ? 1.0f : -1.0f;
			velocity.x = dir * 150.0f;
		}
		state_machine.switch_state("TakeHit");
		LevelMgr::instance()->trigger_hit_feedback(cfg.enemy_shake, cfg.enemy_hitstop, cfg.enemy_shake_duration);
	}
	else {
		// 死亡反馈：立即进入死亡状态，避免受击动画延迟死亡表现
		state_machine.switch_state("Death");
		Mix_PlayChannel(-1, ResMgr::instance()->find_audio("enemy_takehit"), 0);
		LevelMgr::instance()->trigger_hit_feedback(cfg.enemy_death_shake, cfg.enemy_death_hitstop, cfg.enemy_shake_duration);
	}
}

void Enemy::attack() {
	if (hp <= 0) return;
	velocity = Vector2(0, 0);
	timer_attack_cd.restart();
	is_attack_cd_comp = false;
	hit_box->set_enabled(true);
}

void Enemy::take_hit() {

}

bool Enemy::can_move_horizontally(float dir) const {
	// 飞行敌人不受平台边缘限制
	if (!enable_gravity) return true;
	return CollisionMgr::instance()->has_ground_ahead(pos, hurt_box->get_size().x * 0.45f, dir, 24.0f);
}

void Enemy::walk() {
	bool dir_right = (pos.x - pos_revive.x) < 0;
	if (!can_move_horizontally(dir_right ? 1.0f : -1.0f)) {
		is_facing_right = !dir_right;
		velocity.x = 0;
		return;
	}
	is_facing_right = dir_right;
	velocity.x = is_facing_right ? SPEED_WALK : -SPEED_WALK;
}

void Enemy::idle() {
	velocity.x = 0;
	if (!enable_gravity) {
		velocity.y = 0;
	}
}

void Enemy::pursuit(Vector2& player_pos) {
	is_facing_right = (player_pos.x - pos.x) > 0;
	if (!enable_gravity) {
		// 飞行敌人：水平追向玩家，并保持略高于玩家的高度
		Vector2 distance = player_pos - pos;
		if (std::abs(distance.x) > 6.0f) {
			velocity.x = is_facing_right ? SPEED_PURSUIT : -SPEED_PURSUIT;
		}
		else {
			velocity.x = 0;
		}
		float target_y = player_pos.y - 90.0f;
		float dy = target_y - pos.y;
		float vy = dy * 2.0f;
		vy = std::max(-SPEED_FLY_VERTICAL, std::min(SPEED_FLY_VERTICAL, vy));
		velocity.y = vy;
		return;
	}

	if (!can_move_horizontally(is_facing_right ? 1.0f : -1.0f)) {
		velocity.x = 0;
		return;
	}
	velocity.x = is_facing_right ? SPEED_PURSUIT : -SPEED_PURSUIT;
}

void Enemy::return_revive() {
	is_facing_right = (pos.x - pos_revive.x) < 0;
	if (!enable_gravity) {
		Vector2 distance = pos_revive - pos;
		if (distance.length() < 4.0f) {
			velocity = Vector2(0, 0);
			return;
		}
		Vector2 dir = distance.normalize();
		velocity = dir * SPEED_WALK;
		return;
	}
	if (!can_move_horizontally(is_facing_right ? 1.0f : -1.0f)) {
		velocity.x = 0;
		return;
	}
	velocity.x = is_facing_right ? SPEED_WALK : -SPEED_WALK;
}

nlohmann::json Enemy::to_json() const {
	Vector2 hit_box_size = hit_box->get_size();
	Vector2 hurt_box_size = hurt_box->get_size();
	int attack_value = Character::attack;

	return nlohmann::json{
		{"name", name},
		{"pos_revive", {pos.x, pos.y}},
		{"hit_box_size", {hit_box_size.x, hit_box_size.y}},
		{"hurt_box_size", {hurt_box_size.x, hurt_box_size.y}},
		{"max_hp",max_hp},
		{"animation_magnification", animation_magnification},
		{"animation_frame_delta", animation_frame_delta},
		{"attack", attack_value},
		{"enable_gravity",saved_gravity_enabled}
	};
}