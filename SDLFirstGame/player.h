#pragma once
#include "res_mgr.h"
#include "character.h"

class Player : public Character {
public:
	enum class Weapon {
		Melee,
		Ranged
	};

public:

	Player();
	
	~Player();

	void init();

	int get_move_axis()const {
		// 1、向右移动  -1、向左移动   0、静止
		return is_right_key_down - is_left_key_down;
	}

	void reset();

	void set_dashing(bool flag) {
		is_dashing = flag;
		if (flag) {
			velocity.x = 0;
		}
		else {
			// 冲刺结束回到正常跑速，避免长距离滑行
			if (velocity.x > SPEED_RUN) velocity.x = SPEED_RUN;
			if (velocity.x < -SPEED_RUN) velocity.x = -SPEED_RUN;
		}
	}

	void set_attacking(bool flag) {
		is_attacking = flag;
	}

	bool get_attacking() {
		return is_attacking;
	}

	float get_current_animation_time() {
		if (current_animation) {
			return current_animation->get_time();
		}
		return 0.0f;
	}

	bool get_dashing() {
		return is_dashing;
	}

	bool can_attack()const {
		return weapon == Weapon::Melee && is_attack_cd_comp && !is_attacking &&
			(is_attack_key_down || attack_buffer_timer > 0);
	}

	bool can_fire_ranged()const {
		return weapon == Weapon::Ranged && is_attack_cd_comp && !is_attacking &&
			(is_attack_key_down || attack_buffer_timer > 0);
	}

	bool is_ranged() const {
		return weapon == Weapon::Ranged;
	}

	int get_combo_step() const {
		return combo_step;
	}

	bool can_jump()const {
		if (jump_buffer_timer <= 0) return false;
		if (jump_count >= max_jump_count) return false;
		// 地面、离开地面后的短暂宽限（土狼时间），或空中二段跳
		return is_on_floor() || coyote_timer > 0 || jump_count > 0;
	}

	bool can_dash()const {
		return is_dash_cd_comp && !is_dashing && is_dash_key_down;
	}

	void set_current_animation(std::string state);
	void switch_state(const std::string& id);

	void on_input(const SDL_Event& msg) override;
	void on_update(float delta) override;
	void on_render(Camera& camera)override;

	void on_hurt() override;
	SDL_Color get_damage_color() const override {
		return SDL_Color{ 255,90,90,255 };
	}

	void attack();
	void fire_ranged();
	void toggle_weapon();
	void jump();
	void dash();
	void hp_returning(int return_hp);

private:
	StateMachine<Player> state_machine;			// 玩家逻辑状态机

	int jump_count = 0;							// 跳跃次数
	int max_jump_count = 2;						// 最大跳跃次数
	float jump_buffer_timer = 0;				// 跳跃输入缓冲
	float attack_buffer_timer = 0;				// 攻击输入缓冲
	float coyote_timer = 0;						// 离地宽限时间

	Timer timer_dash_cd;
	bool is_dashing = false;
	bool is_dash_cd_comp = true;				// 闪避冷却是否结束

	Timer timer_attack_cd;
	bool is_attacking = false;
	bool is_attack_cd_comp = true;				// 攻击冷却是否结束

	Weapon weapon = Weapon::Melee;				// 当前武器
	int combo_step = 0;							// 当前近战连段序号（0/1/2）
	float combo_timer = 0;						// 连段保持窗口

	TTF_Font* font = nullptr;					// 字体
	Text text_hp;								// 血量
	Text text_attack;							// 攻击力
	Text text_weapon;							// 当前武器与连段

	bool is_left_key_down = false;
	bool is_right_key_down = false;
	bool is_jump_key_down = false;
	bool is_dash_key_down = false;
	bool is_attack_key_down = false;

	void clear_input();

private:
	const float CD_DASH = 0.5f;
	const float CD_ATTACK = 0.3f;
	const float SPEED_RUN = 300.0f;
	const float SPEED_JUMP = 800.0f;
	const float SPEED_DASH = 1500.0f;
	const float GROUND_ACCEL = 3000.0f;			// 地面加速度
	const float GROUND_DECEL = 3600.0f;			// 地面减速度
	const float AIR_ACCEL = 2200.0f;			// 空中加速度
	const float AIR_DECEL = 1200.0f;			// 空中减速度
	const float JUMP_BUFFER_TIME = 0.12f;		// 跳跃缓冲时间
	const float ATTACK_BUFFER_TIME = 0.15f;		// 攻击缓冲时间
	const float COYOTE_TIME = 0.1f;				// 土狼时间
	const float JUMP_CUT_MIN_SPEED = 180.0f;	// 松键截断跳跃的最小速度
	const float JUMP_CUT_FACTOR = 0.45f;		// 松键截断跳跃比例
};
