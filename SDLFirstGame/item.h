#pragma once
#include "vector2.h"
#include "animation.h"
#include "collision_mgr.h"
#include <json.hpp>

class Item {
public:
	Item(Vector2 p);
	Item(std::string name, Vector2 p);
	Item(nlohmann::json& json);

	~Item();

	CollisionBox* get_block_box() {
		return block_box;
	}

	void set_pos(Vector2 p) {
		pos = p;
	}

	Vector2 get_pos() {
		return pos;
	}

	std::string get_name() {
		return name;
	}

	void plus_magnification(float val) {
		set_magnification(animation_magnification + val);
	}

	void minus_magnification(float val) {
		set_magnification(animation_magnification - val);
	}

	void set_magnification(float val) {
		if (val < 0.1f) val = 0.1f;
		if (animation_magnification <= 0) return;
		float ratio = val / animation_magnification;
		animation_magnification = val;
		if (!animation) return;
		animation->set_size(animation_magnification);
		block_box_size = block_box_size * ratio;
		block_box->set_size(block_box_size);
	}

	float get_magnification() const {
		return animation_magnification;
	}

	bool get_is_block() const {
		return is_block;
	}

	void set_is_block(bool flag) {
		is_block = flag;
		if (block_box) {
			block_box->set_enabled(flag);
		}
	}

	Vector2 get_block_box_size() const {
		return block_box_size;
	}

	void set_block_box_size(const Vector2& size) {
		block_box_size = Vector2(size.x < 0 ? 0 : size.x, size.y < 0 ? 0 : size.y);
		if (block_box) {
			block_box->set_size(block_box_size);
		}
	}

	void set_animation_frame_delta(float delta) {
		animation_frame_delta = delta > 0 ? delta : 0.1f;
		if (animation) animation->set_interval(animation_frame_delta);
	}

	nlohmann::json to_json() const;

	void init();
	void on_update(float delta);
	void on_render(Camera& camera);

protected:
	std::string name;
	Vector2 pos;									// 位置
	float animation_magnification = 1;				// 放大倍数
	float animation_frame_delta = 0.1f;				// 动画每帧时间
	bool is_facing_right = true;
	bool is_block = false;							// 是否开启碰撞
	Vector2 block_box_size;							// 碰撞箱大小
	CollisionBox* block_box = nullptr;
	Animation* animation = nullptr;
};
