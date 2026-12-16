#pragma once

#include "vector2.h"
#include "animation.h"
#include "state_machine.h"
#include "collision_mgr.h"

class Character {
public:
	Character();
	~Character();

	std::string get_name() {
		return name;
	}

	int get_hp() {
		return hp;
	}

	void plus_max_hp(int plus_hp) {
		max_hp += plus_hp;
		hp += plus_hp;
	}

	int get_max_hp() {
		return max_hp;
	}

	void plus_attack(int plus_attack) {
		attack += plus_attack;
		hit_box->set_damage(attack);
	}

	void plus_magnification(float val) {
		set_magnification(animation_magnification + val);
	}

	void minus_magnification(float val) {
		set_magnification(animation_magnification - val);
	}

	void set_magnification(float val) {
		float new_mag = val < 0.2f ? 0.2f : val;
		if (animation_magnification <= 0) return;
		float ratio = new_mag / animation_magnification;
		animation_magnification = new_mag;
		for (auto& anim : animation_pool) {
			if (anim.second) anim.second->set_size(animation_magnification);
		}
		// 按比例缩放碰撞箱，避免多次缩放后尺寸指数累积
		hurt_box->set_size(hurt_box->get_size() * ratio);
		block_box->set_size(block_box->get_size() * ratio);
	}

	float get_magnification() const {
		return animation_magnification;
	}

	int get_damagge() {
		return attack;
	}

	void set_pos(const Vector2& pos) {
		this->pos = pos;
	}

	const Vector2& get_pos() {
		return pos;
	}

	const bool facing_right() {
		return is_facing_right;
	}

	void set_velocity(const Vector2& velocity) {
		this->velocity = velocity;
	}

	const Vector2& get_velocity() {
		return velocity;
	}

	void set_gravity_enabled(bool flag) {
		enable_gravity = flag;
	}

	CollisionBox* get_hit_box() {
		return hit_box;
	}

	bool is_gravity_enabled() const {
		return enable_gravity;
	}

	CollisionBox* get_hurt_box() {
		return hurt_box;
	}

	CollisionBox* get_block_box() {
		return block_box;
	}

	void set_on_floor(bool flag) {
		on_floor = flag;
	}

	bool is_on_floor()const {
		return on_floor;
	}

	void make_invulnerable() {
		is_invulnerable = true;
		timer_invulnerable_status.restart();
	}

	virtual void on_input(const SDL_Event& msg);
	virtual void on_update(float delta);
	virtual void on_render(Camera& camera);

	virtual void on_hurt();
	virtual void decrease_hp(int damage);
	virtual SDL_Color get_damage_color() const {
		return SDL_Color{ 255,220,120,255 };
	}

	void set_animation(const std::string& id);

	float get_animation_frame_delta() const {
		return animation_frame_delta;
	}

	void set_animation_interval(float interval) {
		if (current_animation) {
			current_animation->set_interval(interval);
		}
	}

protected:
	const float GRAVITY = 980 * 2;									// 重力大小

protected:
	std::string name;												// 角色名字
	int hp = 0;														// 角色生命值
	int max_hp = 0;													// 角色最大生命值
	int attack = 0;													// 角色攻击力
	Vector2 pos;													// 角色脚底位置
	Vector2 velocity;												// 角色速度
	bool on_floor = false;											// 角色是否在地板上
	bool is_facing_right = true;									// 角色是否面朝右
	bool enable_gravity = true;										// 启用重力模拟
	bool is_invulnerable = false;									// 角色是否进入无敌状态
	Timer timer_invulnerable_status;								// 无敌状态定时器
	float hit_flash_timer = 0;										// 受击闪白剩余时间
	CollisionBox* block_box = nullptr;								// 阻挡碰撞箱
	CollisionBox* hit_box = nullptr;								// 攻击碰撞箱
	CollisionBox* hurt_box = nullptr;								// 受击碰撞箱
	Animation* current_animation = nullptr;							// 当前角色动画
	std::unordered_map<std::string, Animation*> animation_pool;		// 动画池
	float animation_magnification = 1;								// 动画放大倍数
	float animation_frame_delta = 0.15;								// 动画帧时间

};