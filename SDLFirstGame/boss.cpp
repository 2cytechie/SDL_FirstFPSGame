#include "boss.h"
#include "res_mgr.h"
#include "level_mgr.h"
#include "game_config.h"

#include <algorithm>
#include <cmath>

namespace {
	float pick_value(const std::vector<float>& values, int idx, float fallback) {
		if (idx < 0 || idx >= (int)values.size()) return fallback;
		return values[idx];
	}
}

Boss::Boss(Vector2 revive_pos) : Enemy(revive_pos) {
	const GameConfig& cfg = GameConfig::instance();

	name = cfg.boss_asset;
	max_hp = cfg.boss_max_hp > 0 ? cfg.boss_max_hp : 1;
	Character::attack = cfg.boss_attack;
	animation_magnification = cfg.boss_magnification > 0.2f ? cfg.boss_magnification : 0.2f;
	animation_frame_delta = cfg.boss_animation_frame_delta > 0.01f ? cfg.boss_animation_frame_delta : 0.15f;
	enable_gravity = true;

	if (cfg.boss_hurt_box.size() >= 2) {
		hurt_box->set_size(Vector2(cfg.boss_hurt_box[0], cfg.boss_hurt_box[1]));
	}
	if (cfg.boss_hit_box.size() >= 2) {
		hit_box->set_size(Vector2(cfg.boss_hit_box[0], cfg.boss_hit_box[1]));
	}

	base_walk_speed = cfg.boss_walk_speed;
	base_pursuit_speed = cfg.boss_pursuit_speed;
	SPEED_WALK = base_walk_speed;
	SPEED_PURSUIT = base_pursuit_speed;
	ATTACK_DIS = cfg.boss_attack_distance;
	PURSUIT_DIS = cfg.boss_pursuit_distance;
	MAX_PURSUIT_DIS = cfg.boss_max_pursuit_distance;
	set_attack_cd(cfg.boss_attack_cd > 0.05f ? cfg.boss_attack_cd : 2.2f);

	Enemy::init();

	base_attack = Character::attack;
	phase_count = (int)cfg.boss_phase_thresholds.size() + 1;
	if (phase_count < 1) phase_count = 1;

	init_orbs();
	font = TTF_OpenFont("resources/IPix.ttf", 20);
	apply_phase(0, false);
}

Boss::~Boss() {
	for (auto& orb : orbs) {
		delete orb.animation;
	}
	orbs.clear();
	if (font) {
		TTF_CloseFont(font);
		font = nullptr;
	}
}

void Boss::init_orbs() {
	const GameConfig& cfg = GameConfig::instance();
	int count = cfg.boss_orb_count;
	if (count < 1 || count > 8) count = std::max(0, std::min(count, 8));
	if (count == 0) return;

	// 优先加载 "<素材>_Idle" 动画，不存在时回退为原始素材名
	const std::string key = cfg.boss_orb_asset + "_Idle";
	const float safe_mag = cfg.boss_orb_magnification > 0.2f ? cfg.boss_orb_magnification : 0.2f;

	for (int i = 0; i < count; i++) {
		Animation* anim = ResMgr::instance()->copy_animation(key);
		if (!anim) {
			anim = ResMgr::instance()->copy_animation(cfg.boss_orb_asset);
		}
		if (!anim) break;
		anim->set_size(safe_mag);
		anim->reset();
		Orb orb;
		orb.animation = anim;
		orb.angle = (float)i / (float)count * 6.2831853f;
		orb.pos = pos;
		orbs.push_back(orb);
	}
}

void Boss::update_orbs(float delta) {
	if (orbs.empty()) return;
	const GameConfig& cfg = GameConfig::instance();
	float radius = cfg.boss_orb_radius;
	for (auto& orb : orbs) {
		if (!orb.animation) continue;
		orb.angle += cfg.boss_orb_speed * delta;
		orb.pos.x = pos.x + std::cos(orb.angle) * radius;
		orb.pos.y = pos.y - hurt_box->get_size().y * 0.5f + std::sin(orb.angle) * radius * 0.35f;
		orb.animation->set_pos(orb.pos);
		orb.animation->on_update(delta);
	}
}

void Boss::apply_phase(int phase, bool announce) {
	const GameConfig& cfg = GameConfig::instance();
	phase = std::max(0, std::min(phase, phase_count - 1));
	current_phase = phase;

	float atk_mult = pick_value(cfg.boss_phase_attack_mult, phase, 1.0f);
	float spd_mult = pick_value(cfg.boss_phase_speed_mult, phase, 1.0f);
	float cd = pick_value(cfg.boss_phase_attack_cd, phase, cfg.boss_attack_cd);

	Character::attack = std::max(0, (int)std::lround(base_attack * atk_mult));
	hit_box->set_damage(Character::attack);
	SPEED_WALK = base_walk_speed * spd_mult;
	SPEED_PURSUIT = base_pursuit_speed * spd_mult;
	set_attack_cd(cd);

	if (phase < (int)cfg.boss_phase_tints.size() && cfg.boss_phase_tints[phase].size() >= 3) {
		const auto& rgb = cfg.boss_phase_tints[phase];
		phase_tint = SDL_Color{
			(Uint8)std::max(0, std::min(255, rgb[0])),
			(Uint8)std::max(0, std::min(255, rgb[1])),
			(Uint8)std::max(0, std::min(255, rgb[2])),
			255
		};
	}
	else {
		phase_tint = SDL_Color{ 255, 255, 255, 255 };
	}

	if (announce) {
		LevelMgr::instance()->trigger_hit_feedback(cfg.boss_phase_shake, cfg.boss_phase_hitstop, cfg.enemy_shake_duration);
		ResMgr::instance()->play_sfx("enemy_takehit");
		if (DEBUG) {
			SDL_Log("Boss enter phase %d/%d attack=%d", current_phase + 1, phase_count, Character::attack);
		}
	}
}

void Boss::update_phase() {
	if (hp <= 0 || max_hp <= 0) return;
	const GameConfig& cfg = GameConfig::instance();
	float ratio = (float)hp / (float)max_hp;
	int target = 0;
	for (float threshold : cfg.boss_phase_thresholds) {
		if (ratio <= threshold) target++;
	}
	target = std::max(0, std::min(target, phase_count - 1));
	if (target != current_phase) {
		apply_phase(target, true);
	}
}

void Boss::on_hurt() {
	if (hp <= 0) {
		// 死亡沿用普通敌人的死亡状态与反馈
		Enemy::on_hurt();
		return;
	}
	// Boss 不被普通受击打断当前攻击与移动节奏，仅触发阶段切换与命中反馈
	update_phase();
	const GameConfig& cfg = GameConfig::instance();
	LevelMgr::instance()->trigger_hit_feedback(cfg.enemy_shake, cfg.enemy_hitstop, cfg.enemy_shake_duration);
}

void Boss::on_update(float delta) {
	Enemy::on_update(delta);
	update_orbs(delta);
}

void Boss::on_render(Camera& camera) {
	// 本体：阶段调色 + 受击闪白
	if (current_animation) {
		Vector2 draw_size = current_animation->get_size();
		Vector2 draw_center{ pos.x, pos.y - draw_size.y / 2 };
		if (camera.is_rect_visible(draw_center, draw_size)) {
			current_animation->on_render_tinted(camera, is_facing_right, phase_tint);
			if (hit_flash_timer > 0) {
				float duration = GameConfig::instance().hit_flash_time;
				float ratio = duration > 0 ? hit_flash_timer / duration : 0.0f;
				ratio = std::max(0.0f, std::min(1.0f, ratio));
				Uint8 alpha = (Uint8)(170.0f * ratio);
				if (alpha > 0) {
					current_animation->on_render_flash(camera, is_facing_right, alpha);
				}
			}
		}
	}

	// 环绕组合（复用现有怪物素材）
	for (auto& orb : orbs) {
		if (!orb.animation) continue;
		Vector2 orb_size = orb.animation->get_size();
		Vector2 orb_center{ orb.pos.x, orb.pos.y - orb_size.y / 2 };
		if (!camera.is_rect_visible(orb_center, orb_size)) continue;
		orb.animation->on_render_tinted(camera, true, phase_tint);
	}

	// 独立 Boss 血条（固定在视口顶部，不随镜头移动，只叠加抖动偏移）
	const GameConfig& cfg = GameConfig::instance();
	Vector2 window = camera.get_window_size();
	Vector2 cam = camera.get_pos() + camera.get_shake_offset();
	float bar_w = (float)std::max(60, cfg.boss_hp_bar_width);
	float bar_h = (float)std::max(6, cfg.boss_hp_bar_height);
	float bar_x = cam.x + (window.x - bar_w) * 0.5f;
	float bar_y = cam.y + (float)cfg.boss_hp_bar_top;

	SDL_Rect frame_rect{
		(int)(bar_x - 3), (int)(bar_y - 3), (int)bar_w + 6, (int)bar_h + 6
	};
	SDL_Rect bar_rect{
		(int)bar_x, (int)bar_y, (int)bar_w, (int)bar_h
	};
	camera.fill_rect(&frame_rect, SDL_Color{ 15, 10, 10, 220 });
	camera.draw_rect(&bar_rect, SDL_Color{ 235, 205, 130, 255 });

	float ratio = max_hp > 0 ? (float)hp / (float)max_hp : 0.0f;
	ratio = std::max(0.0f, std::min(1.0f, ratio));
	if (ratio > 0.0f) {
		SDL_Rect fill_rect{
			(int)bar_x + 1,
			(int)bar_y + 1,
			std::max(1, (int)((bar_w - 2) * ratio)),
			std::max(1, (int)bar_h - 2)
		};
		// 阶段越高血条颜色越偏紫红
		SDL_Color fill_color = current_phase == 0
			? SDL_Color{ 215, 60, 60, 255 }
			: (current_phase == 1 ? SDL_Color{ 245, 140, 45, 255 } : SDL_Color{ 205, 90, 250, 255 });
		camera.fill_rect(&fill_rect, fill_color);
	}

	// 阶段阈值刻度
	for (float threshold : cfg.boss_phase_thresholds) {
		if (threshold <= 0.0f || threshold >= 1.0f) continue;
		SDL_Rect tick{
			(int)(bar_x + bar_w * threshold) - 1,
			(int)bar_y - 3,
			2,
			(int)bar_h + 6
		};
		camera.fill_rect(&tick, SDL_Color{ 255, 255, 255, 230 });
	}

	if (font) {
		std::string label = u8"BOSS 阶段 " + std::to_string(current_phase + 1) + "/" + std::to_string(phase_count);
		if (phase_text.text != label || phase_text.font != font) {
			phase_text.set(label, font, Vector2(0, 0),
				Text::TextType::Center, SDL_Color{ 255, 240, 200, 255 });
		}
		phase_text.position = Vector2(cam.x + window.x * 0.5f, bar_y + bar_h + 16);
		camera.draw_text(&phase_text);
	}
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
