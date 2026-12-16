#pragma once

#include "singleton.h"
#include "vector2.h"
#include "camera.h"

#include <SDL.h>
#include <cstddef>
#include <vector>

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
	// pixelfx 精灵表命中/死亡特效
	void spawn_hit_fx(const Vector2& pos);
	void spawn_death_fx(const Vector2& pos);
	void spawn_damage_number(const Vector2& pos, int damage, SDL_Color color);
	void on_update(float delta);
	void on_render(Camera& camera);
	void clear();

private:
	ParticleMgr() = default;
	~ParticleMgr() = default;

	struct FxFrame {
		SDL_Rect src{ 0, 0, 0, 0 };
		float duration = 0.03f;
	};

	struct FxClip {
		SDL_Texture* texture = nullptr;
		std::vector<FxFrame> frames;
		Vector2 pivot{ 0.0f, 0.0f };
		bool loaded = false;
		bool failed = false;
	};

	struct ActiveFx {
		FxClip* clip = nullptr;
		Vector2 pos;
		size_t frame = 0;
		float frame_time = 0.0f;
	};

	void ensure_loaded(SDL_Renderer* renderer);
	bool load_clip(FxClip& clip, SDL_Renderer* renderer, const char* image_path, const char* json_path);
	void spawn_fx(FxClip& clip, const Vector2& pos);
	void render_clip(Camera& camera, const ActiveFx& fx);

	FxClip hit_fx;
	FxClip death_fx;
	std::vector<ActiveFx> effects;
	std::vector<DamageNumber> damage_numbers;
	TTF_Font* font = nullptr;
};
