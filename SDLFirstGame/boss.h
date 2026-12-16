#pragma once
#include "enemy.h"
#include "text.h"

#include <vector>

// 第 4 关末尾的多阶段 Boss：复用现有敌人素材（放大、调色、环绕组合），
// 拥有独立顶部血条与阶段切换，参数全部来自 config.json
class Boss : public Enemy {
public:
	Boss(Vector2 revive_pos);
	~Boss() override;

	bool is_boss() const override { return true; }

	int get_phase() const { return current_phase; }
	int get_phase_count() const { return phase_count; }

	void on_update(float delta) override;
	void on_render(Camera& camera) override;
	void on_hurt() override;

private:
	struct Orb {
		Animation* animation = nullptr;
		Vector2 pos;
		float angle = 0.0f;
	};

	std::vector<Orb> orbs;
	TTF_Font* font = nullptr;
	Text phase_text;

	int current_phase = 0;
	int phase_count = 1;
	int base_attack = 0;
	float base_walk_speed = 0.0f;
	float base_pursuit_speed = 0.0f;
	SDL_Color phase_tint{ 255, 255, 255, 255 };

	void init_orbs();
	void update_orbs(float delta);
	void update_phase();
	void apply_phase(int phase, bool announce);
};
