#include "particle_mgr.h"

#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <string>

void ParticleMgr::spawn_hit_burst(const Vector2& pos, SDL_Color color, int count) {
	for (int i = 0; i < count; i++) {
		Particle p;
		float angle = (rand() % 360) * 3.1415926f / 180.0f;
		float speed = 60.0f + (rand() % 180);
		p.pos = pos;
		p.vel = Vector2(std::cos(angle) * speed, std::sin(angle) * speed - 30.0f);
		p.max_life = 0.25f + (rand() % 25) / 100.0f;
		p.life = p.max_life;
		p.size = 3.0f + (rand() % 4);
		p.color = color;
		particles.push_back(p);
	}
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
	for (auto& p : particles) {
		p.vel.y += 420.0f * delta;
		p.pos += p.vel * delta;
		p.life -= delta;
	}
	particles.erase(std::remove_if(particles.begin(), particles.end(),
		[](const Particle& p) { return p.life <= 0; }), particles.end());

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

void ParticleMgr::on_render(Camera& camera) {
	for (const auto& p : particles) {
		if (p.life <= 0) continue;
		float ratio = p.life / (p.max_life > 0 ? p.max_life : 1.0f);
		SDL_Color c = p.color;
		c.a = (Uint8)(255 * (ratio > 1 ? 1 : ratio));
		SDL_Rect rect{
			(int)(p.pos.x - p.size / 2),
			(int)(p.pos.y - p.size / 2),
			(int)p.size,
			(int)p.size
		};
		camera.fill_rect(&rect, c);
	}

	for (auto& n : damage_numbers) {
		if (n.life <= 0) continue;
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
	particles.clear();
	for (auto& n : damage_numbers) {
		if (n.texture) {
			SDL_DestroyTexture(n.texture);
			n.texture = nullptr;
		}
	}
	damage_numbers.clear();
}
