#include "victory_scene.h"
#include "scene_mgr.h"
#include "res_mgr.h"
#include "level_mgr.h"
#include "game_config.h"
#include "game_rules.h"
#include "input_mgr.h"

#include <cstdio>
#include <cmath>

void VictoryScene::on_enter() {
	font_max = TTF_OpenFont("resources/IPix.ttf", 78);
	font = TTF_OpenFont("resources/IPix.ttf", 28);
	font_small = TTF_OpenFont("resources/IPix.ttf", 20);

	title.set(u8"通关成功！", font_max, { window_size.x / 2, window_size.y / 10 * 1.6f });

	const GameConfig& cfg = GameConfig::instance();
	float run_time = LevelMgr::instance()->get_run_time();
	int kills = LevelMgr::instance()->get_total_kills();
	int damage = LevelMgr::instance()->get_total_damage_taken();
	int hits = LevelMgr::instance()->get_total_hits_taken();

	ScoreParams params;
	params.time_points = cfg.score_time_points;
	params.damage_points = cfg.score_damage_points;
	params.kill_points = cfg.score_kill_points;
	params.time_par = cfg.score_time_par;
	params.time_penalty = cfg.score_time_penalty_per_sec;
	params.damage_penalty = cfg.score_damage_penalty_per_point;
	params.kill_points_per_kill = cfg.score_kill_points_per_kill;
	ScoreBreakdown score = compute_score(run_time, kills, damage, params);
	char rank = rank_for_score(score.total, cfg.rank_s, cfg.rank_a, cfg.rank_b);

	objective_text.set(u8"目标达成：四关通关，终点 Boss 已击败", font_small, { window_size.x / 2, window_size.y / 10 * 2.75f }, Text::TextType::Center, SDL_Color{ 60, 90, 40, 255 });

	char buf[160];
	std::snprintf(buf, sizeof(buf), u8"通关用时: %.1f 秒（标准时间 %.0f 秒）", run_time, cfg.score_time_par);
	time_text.set(buf, font, { window_size.x / 2, window_size.y / 10 * 4.0f });

	std::snprintf(buf, sizeof(buf), u8"击杀敌人: %d（得分 %d / %d）", kills, score.kill_score, cfg.score_kill_points);
	kill_text.set(buf, font, { window_size.x / 2, window_size.y / 10 * 4.9f });

	std::snprintf(buf, sizeof(buf), u8"受到伤害: %d（受击 %d 次，得分 %d / %d）", damage, hits, score.damage_score, cfg.score_damage_points);
	damage_text.set(buf, font, { window_size.x / 2, window_size.y / 10 * 5.8f });

	std::snprintf(buf, sizeof(buf), u8"综合评分: %d / %d（用时 %d / %d）", score.total,
		cfg.score_time_points + cfg.score_kill_points + cfg.score_damage_points,
		score.time_score, cfg.score_time_points);
	score_text.set(buf, font, { window_size.x / 2, window_size.y / 10 * 6.7f }, Text::TextType::Center, SDL_Color{ 255, 220, 150, 255 });

	std::snprintf(buf, sizeof(buf), u8"评级: %c", rank);
	rank_text.set(buf, font_max, { window_size.x / 2, window_size.y / 10 * 8.0f }, Text::TextType::Center, SDL_Color{ 255, 190, 80, 255 });

	hint.set(u8"按 Enter / Esc / 手柄 A或B / 鼠标 返回主菜单", font_small, { window_size.x / 2, window_size.y - 42 }, Text::TextType::Center);

	ResMgr::instance()->play_sfx("ui_confirm");
}

void VictoryScene::on_update(float delta) {
	InputManager* input = InputManager::instance();
	if (input->menu_confirm_just() || input->menu_back_just() || input->mouse_just_clicked()) {
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
	}
	(void)delta;
}

void VictoryScene::on_render(Camera& camera) {
	camera.reset();
	SDL_Color bg_color{ 30, 40, 60, 255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	camera.draw_text(&title);
	camera.draw_text(&objective_text);
	camera.draw_text(&time_text);
	camera.draw_text(&kill_text);
	camera.draw_text(&damage_text);
	camera.draw_text(&score_text);
	camera.draw_text(&rank_text);
	camera.draw_text(&hint);
}

void VictoryScene::on_input(const SDL_Event& msg) {
	(void)msg;
}

void VictoryScene::on_exit() {
	TTF_CloseFont(font_small);
	TTF_CloseFont(font);
	TTF_CloseFont(font_max);
	font = nullptr;
	font_max = nullptr;
	font_small = nullptr;
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
