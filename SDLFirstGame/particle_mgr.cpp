#include "particle_mgr.h"

#include <SDL_image.h>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

void ParticleMgr::ensure_loaded(SDL_Renderer* renderer) {
	if (!hit_fx.loaded && !hit_fx.failed) {
		if (!load_clip(hit_fx, renderer,
			"resources/fx/hit-spark.png", "resources/fx/hit-spark.json")) {
			hit_fx.failed = true;
		}
	}
	if (!death_fx.loaded && !death_fx.failed) {
		if (!load_clip(death_fx, renderer,
			"resources/fx/poof.png", "resources/fx/poof.json")) {
			death_fx.failed = true;
		}
	}
}

bool ParticleMgr::load_clip(FxClip& clip, SDL_Renderer* renderer, const char* image_path, const char* json_path) {
	std::ifstream f(json_path);
	if (!f.is_open()) {
		SDL_Log("Failed to open pixelfx json: %s", json_path);
		return false;
	}

	nlohmann::json data;
	try {
		f >> data;
	}
	catch (const nlohmann::json::exception& e) {
		SDL_Log("Failed to parse pixelfx json %s: %s", json_path, e.what());
		return false;
	}

	SDL_Texture* texture = IMG_LoadTexture(renderer, image_path);
	if (!texture) {
		SDL_Log("Failed to load pixelfx texture %s: %s", image_path, IMG_GetError());
		return false;
	}

	try {
		clip.frames.clear();
		for (const auto& item : data.at("frames")) {
			const auto& rect = item.at("frame");
			FxFrame frame;
			frame.src.x = rect.at("x").get<int>();
			frame.src.y = rect.at("y").get<int>();
			frame.src.w = rect.at("w").get<int>();
			frame.src.h = rect.at("h").get<int>();
			int duration_ms = item.value("duration", 33);
			frame.duration = duration_ms > 0 ? duration_ms / 1000.0f : 1.0f / 30.0f;
			clip.frames.push_back(frame);
		}
		if (clip.frames.empty()) {
			throw std::runtime_error("no frames");
		}
		const auto& pivot = data.at("meta").at("pixelfx").at("pivot");
		clip.pivot = Vector2(pivot.at(0).get<float>(), pivot.at(1).get<float>());
	}
	catch (const std::exception& e) {
		SDL_Log("Invalid pixelfx sheet %s: %s", json_path, e.what());
		SDL_DestroyTexture(texture);
		clip.frames.clear();
		return false;
	}

	clip.texture = texture;
	clip.loaded = true;
	clip.failed = false;
	return true;
}

void ParticleMgr::spawn_fx(FxClip& clip, const Vector2& pos) {
	ActiveFx fx;
	fx.clip = &clip;
	fx.pos = pos;
	effects.push_back(fx);
}

void ParticleMgr::spawn_hit_fx(const Vector2& pos) {
	spawn_fx(hit_fx, pos);
}

void ParticleMgr::spawn_death_fx(const Vector2& pos) {
	spawn_fx(death_fx, pos);
}

void ParticleMgr::spawn_damage_number(const Vector2& pos, int damage, SDL_Color color) {
	DamageNumber n;
	n.pos = pos;
	n.vel = Vector2((rand() % 61 - 30), -80.0f);
	n.life = 0.75f;
	n.max_life = 0.75f;
	n.value = damage;
	n.color = color;
	damage_numbers.push_back(n);
}

void ParticleMgr::on_update(float delta) {
	for (auto& fx : effects) {
		if (!fx.clip || fx.clip->failed || fx.clip->frames.empty()) continue;
		fx.frame_time += delta;
		while (fx.frame < fx.clip->frames.size()) {
			float duration = fx.clip->frames[fx.frame].duration;
			if (duration <= 0.0f) duration = 1.0f / 30.0f;
			if (fx.frame_time < duration) break;
			fx.frame_time -= duration;
			fx.frame++;
		}
	}
	effects.erase(std::remove_if(effects.begin(), effects.end(),
		[](const ActiveFx& fx) {
			return !fx.clip || fx.clip->failed || fx.frame >= fx.clip->frames.size();
		}), effects.end());

	for (auto& n : damage_numbers) {
		n.vel.y += 90.0f * delta;
		n.pos += n.vel * delta;
		n.life -= delta;
		if (n.life <= 0 && n.texture) {
			SDL_DestroyTexture(n.texture);
			n.texture = nullptr;
		}
	}
	damage_numbers.erase(std::remove_if(damage_numbers.begin(), damage_numbers.end(),
		[](const DamageNumber& n) { return n.life <= 0; }), damage_numbers.end());
}

void ParticleMgr::render_clip(Camera& camera, const ActiveFx& fx) {
	if (!fx.clip || !fx.clip->loaded || fx.frame >= fx.clip->frames.size()) return;
	const FxFrame& frame = fx.clip->frames[fx.frame];
	SDL_FRect dst{
		fx.pos.x - fx.clip->pivot.x,
		fx.pos.y - fx.clip->pivot.y,
		(float)frame.src.w,
		(float)frame.src.h
	};
	camera.render_texture(fx.clip->texture, &frame.src, &dst, 0, nullptr);
}

void ParticleMgr::on_render(Camera& camera) {
	ensure_loaded(camera.renderer);

	for (const auto& fx : effects) {
		if (!camera.is_rect_visible(fx.pos, Vector2(64.0f, 64.0f))) continue;
		render_clip(camera, fx);
	}

	for (auto& n : damage_numbers) {
		if (n.life <= 0) continue;
		if (!camera.is_rect_visible(n.pos, Vector2(64.0f, 32.0f), 32.0f)) continue;
		if (!n.texture) {
			if (!font) {
				font = TTF_OpenFont("resources/IPix.ttf", 24);
			}
			if (!font) continue;
			std::string text = "-" + std::to_string(n.value);
			SDL_Surface* surface = TTF_RenderUTF8_Blended(font, text.c_str(), n.color);
			if (!surface) continue;
			n.size.x = surface->w;
			n.size.y = surface->h;
			n.texture = SDL_CreateTextureFromSurface(camera.renderer, surface);
			SDL_FreeSurface(surface);
			if (!n.texture) continue;
		}

		float ratio = n.life / (n.max_life > 0 ? n.max_life : 1.0f);
		SDL_FRect dst{
			n.pos.x - n.size.x / 2,
			n.pos.y - n.size.y / 2,
			n.size.x,
			n.size.y
		};
		SDL_SetTextureAlphaMod(n.texture, (Uint8)(255 * (ratio > 1 ? 1 : ratio)));
		camera.render_texture(n.texture, nullptr, &dst, 0, nullptr);
		SDL_SetTextureAlphaMod(n.texture, 255);
	}
}

void ParticleMgr::clear() {
	effects.clear();
	for (auto& n : damage_numbers) {
		if (n.texture) {
			SDL_DestroyTexture(n.texture);
			n.texture = nullptr;
		}
	}
	damage_numbers.clear();
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
