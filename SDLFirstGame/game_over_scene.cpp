#include "game_over_scene.h"
#include "scene_mgr.h"
#include "res_mgr.h"
#include "input_mgr.h"

#include <cmath>

GameOverScene::GameOverScene() = default;

GameOverScene::~GameOverScene() = default;

void GameOverScene::on_enter() {
	select_game = 0;

	font_max = TTF_OpenFont("resources/IPix.ttf", 100);
	font = TTF_OpenFont("resources/IPix.ttf", 30);
	game_over.set(u8"游戏结束", font_max, { window_size.x / 2,window_size.y / 10 * 3 });		// 游戏结束
	resume.set(u8"继续游戏", font, { window_size.x / 2,window_size.y / 10 * 5 });				// 继续游戏
	menu.set(u8"游戏菜单", font, { window_size.x / 2,window_size.y / 10 * 6 });					// 游戏菜单
	exit_game.set(u8"退出游戏", font, { window_size.x / 2,window_size.y / 10 * 7 });			// 退出游戏

	ResMgr::instance()->play_sfx_on_channel("loss", 1, 0);
}

void GameOverScene::on_update(float delta) {
	InputManager* input = InputManager::instance();
	if (input->menu_up_just()) {
		select_game = select_game <= 0 ? 0 : select_game - 1;
		ResMgr::instance()->play_sfx("ui_switch");
	}
	else if (input->menu_down_just()) {
		select_game = select_game >= 2 ? 2 : select_game + 1;
		ResMgr::instance()->play_sfx("ui_switch");
	}

	auto activate = [&]() {
		if (select_game == 0) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
		}
		else if (select_game == 1) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
		}
		else {
			ResMgr::instance()->play_sfx("ui_confirm");
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Exit);
		}
	};

	if (input->menu_confirm_just()) {
		if (select_game != 2) ResMgr::instance()->play_sfx("ui_confirm");
		activate();
		return;
	}
	if (input->mouse_just_clicked()) {
		Vector2 m = input->mouse_pos();
		for (int i = 0; i < 3; i++) {
			float y = window_size.y / 10.0f * (5 + i);
			if (std::abs(m.x - window_size.x / 2.0f) <= 130 && std::abs(m.y - y) <= 24) {
				select_game = i;
				ResMgr::instance()->play_sfx("ui_confirm");
				activate();
				return;
			}
		}
	}
	(void)delta;
}

void GameOverScene::on_render(Camera& camera) {
	camera.reset();
	// 背景
	SDL_Color bg_color{ 135, 206, 235, 255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	// 选择框
	SDL_Color select_color{ 10, 10, 255, 255 };
	Vector2 size{ 260,50 };
	SDL_Rect dst{ window_size.x / 2 - size.x / 2, window_size.y / 10 * (5 + select_game) - size.y / 2,size.x,size.y };
	camera.draw_rect(&dst, select_color);

	camera.draw_text(&game_over);
	camera.draw_text(&resume);
	camera.draw_text(&menu);
	camera.draw_text(&exit_game);
}

void GameOverScene::on_input(const SDL_Event& msg) {
	(void)msg;
}

void GameOverScene::on_exit() {
	TTF_CloseFont(font);
	TTF_CloseFont(font_max);
	font = nullptr;
	font_max = nullptr;
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
