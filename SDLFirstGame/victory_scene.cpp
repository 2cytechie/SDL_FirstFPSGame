#include "victory_scene.h"
#include "scene_mgr.h"
#include "res_mgr.h"
#include "level_mgr.h"

#include <cstdio>

VictoryScene::VictoryScene() = default;

VictoryScene::~VictoryScene() = default;

void VictoryScene::on_enter() {
	font_max = TTF_OpenFont("resources/IPix.ttf", 90);
	font = TTF_OpenFont("resources/IPix.ttf", 30);

	title.set(u8"通关成功！", font_max, { window_size.x / 2, window_size.y / 10 * 3 });

	char buf[64];
	snprintf(buf, sizeof(buf), u8"通关用时: %.1f 秒", LevelMgr::instance()->get_run_time());
	time_text.set(buf, font, { window_size.x / 2, window_size.y / 10 * 5 });

	kill_text.set(u8"击杀敌人: " + std::to_string(LevelMgr::instance()->get_total_kills()),
		font, { window_size.x / 2, window_size.y / 10 * 6 });

	hint.set(u8"按 Enter / Esc 返回主菜单", font, { window_size.x / 2, window_size.y / 10 * 8 });

	Mix_PlayChannel(-1, ResMgr::instance()->find_audio("ui_confirm"), 0);
}

void VictoryScene::on_update(float delta) {
}

void VictoryScene::on_render(Camera& camera) {
	camera.reset();
	SDL_Color bg_color{ 30, 40, 60, 255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	camera.draw_text(&title);
	camera.draw_text(&time_text);
	camera.draw_text(&kill_text);
	camera.draw_text(&hint);
}

void VictoryScene::on_input(const SDL_Event& msg) {
	if (msg.type == SDL_KEYDOWN) {
		switch (msg.key.keysym.sym) {
		case SDLK_RETURN:
		case SDLK_KP_ENTER:
		case SDLK_ESCAPE:
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
			break;
		default:
			break;
		}
	}
}

void VictoryScene::on_exit() {
	TTF_CloseFont(font);
	TTF_CloseFont(font_max);
	font = nullptr;
	font_max = nullptr;
}
