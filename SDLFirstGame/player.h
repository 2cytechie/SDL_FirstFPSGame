#pragma once
#include "res_mgr.h"
#include "character.h"

class Player : public Character {
public:

	Player();
	
	~Player();

	void init();

	int get_move_axis()const {
		// 1、向右移动  -1、向左移动   0、静止
		return is_right_key_down - is_left_key_down;
	}

	void reset();

	// 按关卡配置重算基础属性与过关成长（level_number=0 时保持角色基础值）
	void apply_level_growth(int level_number);

	// 角色差异、技能与临时增益
	int get_character_index() const { return character_index; }
	int get_effective_attack() const;
	float get_skill_cd_remaining() const { return skill_cd_timer; }
	bool can_activate_skill() const {
		return hp > 0 && skill_cd_timer <= 0.0f && !is_attacking && !is_dashing && !skill_hit_active;
	}
	bool activate_skill();
	void apply_pickup(int type);
	void show_toast(const std::string& msg);
	void decrease_hp(int damage) override;

	void set_dashing(bool flag) {
		is_dashing = flag;
		if (flag) {
			velocity.x = 0;
		}
		else {
			// 冲刺结束回到正常跑速，避免长距离滑行
			if (velocity.x > move_speed) velocity.x = move_speed;
			if (velocity.x < -move_speed) velocity.x = -move_speed;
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
		return is_attack_cd_comp && !is_attacking && !skill_hit_active &&
			(is_attack_key_down || attack_buffer_timer > 0);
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

	int combo_step = 0;							// 当前近战连段序号（0/1/2）
	float combo_timer = 0;						// 连段保持窗口

	TTF_Font* font = nullptr;					// 字体
	TTF_Font* hud_font = nullptr;				// 技能/增益 HUD 字体
	Text text_hp;								// 血量
	Text text_attack;							// 攻击力
	Text text_skill;							// 技能冷却
	Text text_buffs;							// 当前增益
	Text text_toast;							// 拾取反馈提示

	int base_max_hp = 75;						// 角色基础生命上限
	int base_attack = 0;						// 角色基础攻击力
	int character_index = 0;					// 角色索引（与 PlayerName 一致）
	float move_speed = 300.0f;					// 角色移动速度
	float growth_hp_mult = 1.0f;				// 生命成长倍率
	float growth_attack_mult = 1.0f;			// 攻击成长倍率
	Vector2 base_hit_box_size{ 100.0f, 100.0f };	// 原始攻击框尺寸（技能结束后恢复）

	// 临时增益
	float atk_buff_mult = 0.0f;
	float atk_buff_timer = 0.0f;
	float speed_buff_mult = 0.0f;
	float speed_buff_timer = 0.0f;
	float guard_reduction = 0.0f;
	float guard_timer = 0.0f;

	// 主动技能
	float skill_cd_timer = 0.0f;
	float skill_cd_total = 8.0f;
	bool skill_hit_active = false;
	bool skill_centered = false;
	float skill_hit_timer = 0.0f;
	float skill_impulse_timer = 0.0f;
	float skill_impulse_speed = 0.0f;
	int skill_impulse_dir = 1;

	// 拾取提示
	std::string toast_text;
	float toast_timer = 0.0f;

	void update_skill_hit_box();
	void end_skill_hit();

	bool is_left_key_down = false;
	bool is_right_key_down = false;
	bool is_jump_key_down = false;
	bool is_dash_key_down = false;
	bool is_attack_key_down = false;
	bool jump_was_held = false;

	void clear_input();

private:
	const float CD_DASH = 0.5f;
	const float CD_ATTACK = 0.3f;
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
