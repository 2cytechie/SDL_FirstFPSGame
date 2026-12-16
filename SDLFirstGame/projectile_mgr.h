#pragma once

#include "singleton.h"
#include "vector2.h"
#include "camera.h"

#include <vector>

class ProjectileMgr : public Singleton<ProjectileMgr> {
	friend Singleton<ProjectileMgr>;
public:
	void spawn_player_projectile(const Vector2& pos, const Vector2& vel, int damage);
	void spawn_enemy_projectile(const Vector2& pos, const Vector2& vel, int damage);
	void on_update(float delta);
	void on_render(Camera& camera);
	void clear();

private:
	ProjectileMgr() = default;
	~ProjectileMgr() = default;

	struct Projectile {
		Vector2 pos;
		Vector2 vel;
		int damage = 0;
		float life = 0;
		float size = 14.0f;
		bool from_player = true;
	};

	std::vector<Projectile> projectiles;
};
