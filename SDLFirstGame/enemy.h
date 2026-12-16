#pragma once
#include "character.h"
#include <json.hpp>
#include <algorithm>
#include <cmath>

class Enemy : public Character {
public:
	Enemy(Vector2 revive_pos);
	Enemy(nlohmann::json& json);

	// 内联默认析构，避免 MSVC 在跨源文件删除 Enemy* 时出现 LNK2001
	virtual ~Enemy() = default;

	void init();

	// Boss 标记：用于跳过全图死亡增益、独立结算掉落与出口封锁
	virtual bool is_boss() const { return false; }

	// 按配置倍率缩放基础数值（只在正式游戏加载时调用，编辑器保持 JSON 基线）
	void apply_difficulty(float hp_mult, float attack_mult) {
		if (is_boss()) return;
		max_hp = std::max(1, (int)std::lround(max_hp * hp_mult));
		hp = max_hp;
		Character::attack = std::max(0, (int)std::lround(Character::attack * attack_mult));
		hit_box->set_damage(Character::attack);
	}

	// 攻击冷却调整（Boss 阶段切换时使用）
	void set_attack_cd(float cd) {
		CD_ATTACK = cd > 0.05f ? cd : 0.05f;
		timer_attack_cd.set_wait_time(CD_ATTACK);
	}

	float get_current_animation_time() {
		if (current_animation) {
			return current_animation->get_time();
		}
		return 0.0f;
	}

	void set_attacking(bool flag) {
		is_attacking = flag;
	}

	void set_saved_gravity_enabled(bool flag) {
		saved_gravity_enabled = flag;
	}

	bool get_saved_gravity_enabled() const {
		return saved_gravity_enabled;
	}

	bool get_attacking() {
		return is_attacking;
	}

	bool can_attack(const Vector2& player_pos) {
		if (hp <= 0) return false;
		Vector2 direction = player_pos - pos;
		bool in_range = (direction.length() <= ATTACK_DIS);
		bool facing_player = (is_facing_right && direction.x > 0) ||
			(!is_facing_right && direction.x < 0);

		return is_attack_cd_comp && !is_attacking && in_range && facing_player;
	}

	bool can_move_horizontally(float dir) const;

	bool can_pursuit(const Vector2& player_pos) {
		if ((pos - pos_revive).length() > MAX_PURSUIT_DIS) {
			return false;
		}
		Vector2 distance = player_pos - pos;
		return distance.length() < PURSUIT_DIS;
	}

	bool need_return(const Vector2& player_pos) {
		return (player_pos - pos).length() > PURSUIT_DIS;
	}

	bool finish_retrun() {
		if (enable_gravity) {
			return std::abs(pos.x - pos_revive.x) < 10.0f;
		}
		return (pos - pos_revive).length() < 16.0f;
	}

	Vector2& get_revive_pos() {
		return pos_revive;
	}

	nlohmann::json to_json() const;

	void on_update(float delta) override;
	void on_render(Camera& camera)override;

	void switch_state(const std::string& id);

	void on_hurt() override;
	void plus_pursuit_dis(float dis) {
		MAX_PURSUIT_DIS += dis;
	}

	void attack();
	void take_hit();
	void walk();
	void idle();
	void pursuit(Vector2& player_pos);
	void return_revive();

protected:
	StateMachine<Enemy> state_machine;			// 敌人逻辑状态机

	Timer timer_attack_cd;
	bool is_attacking = false;
	bool is_attack_cd_comp = true;				// 攻击冷却是否结束

	Timer timer_render_hp;						// 绘制血条计时器
	bool is_render_hp = false;					// 是否绘制血条

	Vector2 pos_revive;							// 出生点
	bool is_pursuiting = false;
	bool saved_gravity_enabled = true;			// 保存关卡时写回的重力设置（编辑模式会临时关闭重力）

	float MAX_PURSUIT_DIS = 1000;				// 最大追击距离
	float SPEED_WALK = 150.0f;					// 行走速度
	float SPEED_PURSUIT = 250.0f;				// 追击速度
	float ATTACK_DIS = 100.0f;					// 攻击距离
	float CD_ATTACK = 2.5f;						// 攻击CD
	float PURSUIT_DIS = 400;					// 追击距离
	float SPEED_FLY_VERTICAL = 180.0f;			// 飞行敌人垂直追击速度

};
