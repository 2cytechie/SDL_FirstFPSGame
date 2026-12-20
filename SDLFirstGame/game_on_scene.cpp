#include "game_on_scene.h"
#include "level_mgr.h"
#include "scene_mgr.h"
#include "particle_mgr.h"
#include "res_mgr.h"
#include "input_mgr.h"

#include <cmath>

GameOnScene::GameOnScene() = default;

GameOnScene::~GameOnScene() = default;

void GameOnScene::on_enter() {
	paused = false;
	pause_select = 0;
	LevelMgr::instance()->load_level(level_num);
	if (playtest) {
		LevelMgr::instance()->hide_level_name();
	}
	// 编辑器试玩时玩家曾被关闭重力，进入正式关卡需要恢复
	if (LevelMgr::instance()->get_player()) {
		LevelMgr::instance()->get_player()->set_gravity_enabled(true);
	}
	pause_font_big = TTF_OpenFont("resources/IPix.ttf", 56);
	pause_font = TTF_OpenFont("resources/IPix.ttf", 30);
}

void GameOnScene::on_update(float delta) {
	InputManager* input = InputManager::instance();

	if (playtest) {
		// 试玩模式：Esc / 暂停键 / 手柄 B 返回编辑器（保留编辑器既有能力）
		if (input->just(InputManager::Action::Pause) || input->menu_back_just()) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
			return;
		}
	}
	else if (!paused && input->just(InputManager::Action::Pause)) {
		paused = true;
		pause_select = 0;
		ResMgr::instance()->play_sfx("ui_confirm");
		return;
	}

	if (paused && !playtest) {
		if (input->just(InputManager::Action::Pause) || input->menu_back_just()) {
			paused = false;
			ResMgr::instance()->play_sfx("ui_switch");
			return;
		}
		if (input->menu_up_just()) {
			pause_select = pause_select <= 0 ? 1 : pause_select - 1;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_down_just()) {
			pause_select = pause_select >= 1 ? 0 : pause_select + 1;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_confirm_just()) {
			ResMgr::instance()->play_sfx("ui_confirm");
			if (pause_select == 0) {
				paused = false;
			}
			else {
				SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
			}
			return;
		}
		if (input->mouse_just_clicked()) {
			Vector2 m = input->mouse_pos();
			for (int i = 0; i < 2; i++) {
				float y = window_size.y / 2.0f + 30 + i * 64;
				if (std::abs(m.x - window_size.x / 2.0f) <= 150 && std::abs(m.y - y) <= 26) {
					pause_select = i;
					ResMgr::instance()->play_sfx("ui_confirm");
					if (i == 0) {
						paused = false;
					}
					else {
						SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
					}
					return;
				}
			}
		}
		return;
	}

	LevelMgr::instance()->on_update(delta);
	// 启用碰撞箱
	if (!LevelMgr::instance()->is_hit_stopped()) {
		CollisionMgr::instance()->process_collide();
	}
	ParticleMgr::instance()->on_update(delta);

	if (LevelMgr::instance()->check_win()) {
		if (playtest) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
			return;
		}
		// 通关第 4 关进入通关结算页
		if (level_num >= 4) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Victory);
			return;
		}
		level_num++;
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
		if (DEBUG) {
			SDL_Log("Next level");
		}
	}
}

void GameOnScene::on_render(Camera& camera) {
	LevelMgr::instance()->on_render(camera);
	ParticleMgr::instance()->on_render(camera);

	// DEBUG 碰撞箱
	if (DEBUG) {
		CollisionMgr::instance()->on_debug_render(camera);
	}

	if (paused && !playtest) {
		render_pause_overlay(camera);
	}
}

void GameOnScene::render_pause_overlay(Camera& camera) {
	Vector2 cam = camera.get_pos() + camera.get_shake_offset();
	SDL_Rect dim{ (int)cam.x, (int)cam.y, (int)window_size.x, (int)window_size.y };
	camera.fill_rect(&dim, SDL_Color{ 0, 0, 0, 150 });

	if (pause_font_big) {
		pause_title.set(u8"已暂停", pause_font_big,
			{ cam.x + window_size.x / 2, cam.y + window_size.y / 2 - 80 },
			Text::TextType::Center, SDL_Color{ 255, 235, 180, 255 });
		camera.draw_text(&pause_title);
	}
	if (pause_font) {
		pause_resume.set(u8"继续游戏", pause_font,
			{ cam.x + window_size.x / 2, cam.y + window_size.y / 2 + 30 },
			Text::TextType::Center, SDL_Color{ 240, 240, 255, 255 });
		pause_menu.set(u8"返回主菜单", pause_font,
			{ cam.x + window_size.x / 2, cam.y + window_size.y / 2 + 94 },
			Text::TextType::Center, SDL_Color{ 240, 240, 255, 255 });
		camera.draw_text(&pause_resume);
		camera.draw_text(&pause_menu);

		SDL_Rect box{
			(int)(cam.x + window_size.x / 2 - 150),
			(int)(cam.y + window_size.y / 2 + 30 + pause_select * 64 - 26),
			300, 52
		};
		camera.draw_rect(&box, SDL_Color{ 90, 160, 255, 255 });

		pause_hint.set(u8"↑↓/W S 选择  Enter/手柄A 确认  Esc/Start 继续  （支持鼠标点击）", pause_font,
			{ cam.x + window_size.x / 2, cam.y + window_size.y - 60 },
			Text::TextType::Center, SDL_Color{ 200, 215, 235, 255 });
		camera.draw_text(&pause_hint);
	}
}

void GameOnScene::on_input(const SDL_Event& msg) {
	// 输入统一由 InputManager 处理
	(void)msg;
}

void GameOnScene::on_exit() {
	playtest = false;
	paused = false;
	if (pause_font) TTF_CloseFont(pause_font);
	if (pause_font_big) TTF_CloseFont(pause_font_big);
	pause_font = nullptr;
	pause_font_big = nullptr;
	LevelMgr::instance()->destory();
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
