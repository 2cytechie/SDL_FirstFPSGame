#include "projectile_mgr.h"
#include "game_config.h"
#include "level_mgr.h"
#include "player.h"
#include "enemy.h"
#include "particle_mgr.h"

#include <algorithm>
#include <cmath>

void ProjectileMgr::spawn_player_projectile(const Vector2& pos, const Vector2& vel, int damage) {
	const GameConfig& cfg = GameConfig::instance();
	if ((int)projectiles.size() >= cfg.projectile_max) return;
	Projectile p;
	p.pos = pos;
	p.vel = vel;
	p.damage = damage;
	p.life = cfg.projectile_life;
	p.size = cfg.projectile_size;
	p.from_player = true;
	projectiles.push_back(p);
}

void ProjectileMgr::spawn_enemy_projectile(const Vector2& pos, const Vector2& vel, int damage) {
	const GameConfig& cfg = GameConfig::instance();
	if ((int)projectiles.size() >= cfg.projectile_max) return;
	Projectile p;
	p.pos = pos;
	p.vel = vel;
	p.damage = damage;
	p.life = cfg.projectile_life;
	p.size = cfg.projectile_size * 0.8f;
	p.from_player = false;
	projectiles.push_back(p);
}

static bool projectile_hits_box(const Vector2& proj_pos, float proj_size,
	const Vector2& box_pos, const Vector2& box_size) {
	return std::fabs(proj_pos.x - box_pos.x) <= (proj_size + box_size.x) / 2 &&
		std::fabs(proj_pos.y - box_pos.y) <= (proj_size + box_size.y) / 2;
}

void ProjectileMgr::on_update(float delta) {
	if (projectiles.empty()) return;
	auto enemies = LevelMgr::instance()->get_enemy_list();
	Player* player = LevelMgr::instance()->get_player();

	for (auto& p : projectiles) {
		p.pos += p.vel * delta;
		p.life -= delta;

		if (p.from_player) {
			for (Enemy* enemy : enemies) {
				if (!enemy) continue;
				if (enemy->get_hp() <= 0) continue;
				CollisionBox* hurt = enemy->get_hurt_box();
				if (projectile_hits_box(p.pos, p.size, hurt->get_pos(), hurt->get_size())) {
					enemy->decrease_hp(p.damage);
					ParticleMgr::instance()->spawn_hit_burst(p.pos, SDL_Color{ 255,220,110,255 }, 6);
					p.life = 0;
					break;
				}
			}
		}
		else if (player && player->get_hp() > 0) {
			CollisionBox* hurt = player->get_hurt_box();
			if (projectile_hits_box(p.pos, p.size, hurt->get_pos(), hurt->get_size())) {
				player->decrease_hp(p.damage);
				ParticleMgr::instance()->spawn_hit_burst(p.pos, SDL_Color{ 255,90,90,255 }, 8);
				p.life = 0;
			}
		}
	}

	projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
		[](const Projectile& p) { return p.life <= 0; }), projectiles.end());
}

void ProjectileMgr::on_render(Camera& camera) {
	for (const auto& p : projectiles) {
		SDL_Color color = p.from_player ? SDL_Color{ 255,220,80,255 } : SDL_Color{ 255,80,80,255 };
		SDL_Rect rect{
			(int)(p.pos.x - p.size / 2),
			(int)(p.pos.y - p.size * 0.2f),
			(int)p.size,
			(int)(p.size * 0.4f)
		};
		camera.fill_rect(&rect, color);
		// 弹道亮芯
		SDL_Rect core{ rect.x + rect.w / 4, rect.y + 1, rect.w / 2, rect.h > 2 ? rect.h - 2 : 1 };
		camera.fill_rect(&core, SDL_Color{ 255,255,230,255 });
	}
}

void ProjectileMgr::clear() {
	projectiles.clear();
}
