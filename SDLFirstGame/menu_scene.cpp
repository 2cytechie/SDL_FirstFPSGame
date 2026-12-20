#include "menu_scene.h"
#include "scene_mgr.h"
#include "character_name.h"
#include "res_mgr.h"
#include "level_mgr.h"
#include "game_on_scene.h"
#include "game_config.h"
#include "input_mgr.h"

#include <cmath>
#include <cstdio>

MenuScene::MenuScene() = default;

MenuScene::~MenuScene() = default;

void MenuScene::on_enter() {
	select_game = 0;

	font = TTF_OpenFont("resources/IPix.ttf", 30);
	start_game.set(u8"开始游戏", font, { window_size.x / 4,window_size.y / 10 * 3 });				// 开始游戏
	playing_instrution.set(u8"游戏玩法", font, { window_size.x / 4,window_size.y / 10 * 4 });		// 游戏玩法
	settings_text.set(u8"设置", font, { window_size.x / 4,window_size.y / 10 * 5 });				// 设置
	edit_game.set(u8"关卡编辑", font, { window_size.x / 4,window_size.y / 10 * 6 });				// 关卡编辑
	exit_game.set(u8"退出游戏", font, { window_size.x / 4,window_size.y / 10 * 7 });				// 退出游戏

	update();
}

void MenuScene::on_update(float delta) {
	animation_player->on_update(delta);

	InputManager* input = InputManager::instance();
	if (input->menu_up_just()) {
		select_game = select_game <= 0 ? 4 : select_game - 1;
		ResMgr::instance()->play_sfx("ui_switch");
	}
	else if (input->menu_down_just()) {
		select_game = select_game >= 4 ? 0 : select_game + 1;
		ResMgr::instance()->play_sfx("ui_switch");
	}
	else if (input->menu_left_just()) {
		select_player = select_player <= 0 ? (int)PlayerName.size() - 1 : select_player - 1;
		ResMgr::instance()->play_sfx("ui_switch");
		update();
	}
	else if (input->menu_right_just()) {
		select_player = select_player >= (int)PlayerName.size() - 1 ? 0 : select_player + 1;
		ResMgr::instance()->play_sfx("ui_switch");
		update();
	}
	else if (input->menu_confirm_just()) {
		ResMgr::instance()->play_sfx("ui_confirm");
		if (select_game == 0) {
			LevelMgr::instance()->select_player(select_player);
			LevelMgr::instance()->reset_run_stats();
			if (auto* game_scene = static_cast<GameOnScene*>(SceneMgr::instance()->get_scene(SceneMgr::SceneType::GameOn))) {
				game_scene->set_level(1);
				game_scene->set_playtest(false);
			}
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
		}
		else if (select_game == 1) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::PlayingInstrution);
		}
		else if (select_game == 2) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Settings);
		}
		else if (select_game == 3) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
		}
		else if (select_game == 4) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Exit);
		}
	}

	// 鼠标点击菜单项
	if (input->mouse_just_clicked()) {
		Vector2 m = input->mouse_pos();
		for (int i = 0; i < 5; i++) {
			float y = window_size.y / 10.0f * (3 + i);
			if (std::abs(m.x - window_size.x / 4.0f) <= 130 && std::abs(m.y - y) <= 24) {
				select_game = i;
				ResMgr::instance()->play_sfx("ui_confirm");
				if (i == 0) {
					LevelMgr::instance()->select_player(select_player);
					LevelMgr::instance()->reset_run_stats();
					if (auto* game_scene = static_cast<GameOnScene*>(SceneMgr::instance()->get_scene(SceneMgr::SceneType::GameOn))) {
						game_scene->set_level(1);
						game_scene->set_playtest(false);
					}
					SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
				}
				else if (i == 1) {
					SceneMgr::instance()->switch_to(SceneMgr::SceneType::PlayingInstrution);
				}
				else if (i == 2) {
					SceneMgr::instance()->switch_to(SceneMgr::SceneType::Settings);
				}
				else if (i == 3) {
					SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
				}
				else {
					SceneMgr::instance()->switch_to(SceneMgr::SceneType::Exit);
				}
				return;
			}
		}
	}
	(void)delta;
}

void MenuScene::on_render(Camera& camera) {
	camera.reset();
	// 背景
	SDL_Color bg_color{ 135, 206, 235, 255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	// 选择框
	SDL_Color select_color{ 10, 10, 255, 255 };
	Vector2 size{ 260,50 };
	SDL_Rect dst{ window_size.x / 4 - size.x / 2, window_size.y / 10 * (3 + select_game) - size.y / 2,size.x,size.y };
	camera.draw_rect(&dst, select_color);

	camera.draw_text(&start_game);
	camera.draw_text(&playing_instrution);
	camera.draw_text(&settings_text);
	camera.draw_text(&edit_game);
	camera.draw_text(&exit_game);
	camera.draw_text(&player_name);
	camera.draw_text(&player_skill);

	animation_player->on_render(camera);
}

void MenuScene::on_input(const SDL_Event& msg) {
	(void)msg;
}

void MenuScene::on_exit() {
	TTF_CloseFont(font);
	font = nullptr;
}

void MenuScene::update() {
	const GameConfig& cfg = GameConfig::instance();
	std::string select_player_name = PlayerName[select_player];
	animation_player = ResMgr::instance()->find_animation(select_player_name + "_Idle");
	animation_player->set_pos(window_size.x / 4 * 3, window_size.y / 10 * 7);
	Vector2 animation_size = animation_player->get_frame_size();
	animation_player->set_size(200 / animation_size.y);
	player_name.set(select_player_name, font, { window_size.x / 4 * 3 ,window_size.y / 10 * 7 + 20 });	// 角色名字
	char buf[192];
	std::snprintf(buf, sizeof(buf), u8"技能: %s  HP %d  攻 %d  速 %d",
		cfg.get_char_skill_name(select_player).c_str(),
		cfg.get_char_base_hp(select_player),
		cfg.get_char_base_attack(select_player),
		(int)cfg.get_char_move_speed(select_player));
	player_skill.set(buf, font, { window_size.x / 4 * 3, window_size.y / 10 * 7 + 52 }, Text::TextType::Center, SDL_Color{ 30, 30, 70, 255 });
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
