#pragma once

#include "singleton.h"
#include "vector2.h"
#include "camera.h"

#include <SDL.h>
#include <vector>

struct Particle {
	Vector2 pos;
	Vector2 vel;
	float life = 0;
	float max_life = 0.3f;
	float size = 4.0f;
	SDL_Color color{ 255,255,255,255 };
};

struct DamageNumber {
	Vector2 pos;
	Vector2 vel;
	float life = 0.7f;
	float max_life = 0.7f;
	int value = 0;
	SDL_Texture* texture = nullptr;
	Vector2 size;
	SDL_Color color{ 255,255,255,255 };
};

class ParticleMgr : public Singleton<ParticleMgr> {
	friend Singleton<ParticleMgr>;
public:
	void spawn_hit_burst(const Vector2& pos, SDL_Color color, int count = 8);
	void spawn_damage_number(const Vector2& pos, int damage, SDL_Color color);
	void on_update(float delta);
	void on_render(Camera& camera);
	void clear();

private:
	ParticleMgr() = default;
	~ParticleMgr() = default;

	std::vector<Particle> particles;
	std::vector<DamageNumber> damage_numbers;
	TTF_Font* font = nullptr;
};
