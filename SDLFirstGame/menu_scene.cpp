#include "menu_scene.h"
#include "scene_mgr.h"
#include "character_name.h"
#include "res_mgr.h"
#include "level_mgr.h"
#include "game_on_scene.h"

MenuScene::MenuScene() = default;

MenuScene::~MenuScene() = default;

void MenuScene::on_enter() {
	select_game = 0;

	font = TTF_OpenFont("resources/IPix.ttf", 30);
	start_game.set(u8"开始游戏", font, { window_size.x / 4,window_size.y / 10 * 4 });				// 开始游戏
	level_select.set(u8"", font, { window_size.x / 4,window_size.y / 10 * 5 });						// 选择关卡
	playing_instrution.set(u8"游戏玩法", font, { window_size.x / 4,window_size.y / 10 * 6 });		// 游戏玩法
	edit_game.set(u8"关卡编辑", font, { window_size.x / 4,window_size.y / 10 * 7 });				// 关卡编辑
	exit_game.set(u8"退出游戏", font, { window_size.x / 4,window_size.y / 10 * 8 });				// 退出游戏
	update_level_text();

	update();
}

void MenuScene::update_level_text() {
	static const char* level_names[] = {
		u8"第1关 余烬沸血",
		u8"第2关 余影渐拓",
		u8"第3关 残响回廊",
		u8"第4关 终幕熔炉"
	};
	std::string text = u8"选择关卡: " + std::string(level_names[select_level - 1]);
	level_select.set(text, font, { window_size.x / 4,window_size.y / 10 * 5 });
}

void MenuScene::on_update(float delta) {
	animation_player->on_update(delta);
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
	SDL_Rect dst{ window_size.x / 4 - size.x / 2, window_size.y / 10 * (4 + select_game) - size.y / 2,size.x,size.y };
	camera.draw_rect(&dst, select_color);

	// 选择框位置按 5 个菜单项计算
	camera.draw_text(&start_game);
	camera.draw_text(&level_select);
	camera.draw_text(&playing_instrution);
	camera.draw_text(&edit_game);
	camera.draw_text(&exit_game);
	camera.draw_text(&player_name);

	animation_player->on_render(camera);

}
void MenuScene::on_input(const SDL_Event& msg) {
	if (msg.type == SDL_KEYDOWN) {
		switch (msg.key.keysym.sym) {
		case SDLK_UP:
		case SDLK_w:
			select_game = select_game <= 0 ? 0 : select_game - 1;
			break;
		case SDLK_DOWN:
		case SDLK_s:
			select_game = select_game >= 4 ? 4 : select_game + 1;
			break;
		case SDLK_LEFT:
		case SDLK_a:
			if (select_game == 1) {
				select_level = select_level <= 1 ? 4 : select_level - 1;
				update_level_text();
			}
			else {
				select_player = select_player <= 0 ? PlayerName.size() - 1 : select_player - 1;
				update();
			}
			break;
		case SDLK_RIGHT:
		case SDLK_d:
			if (select_game == 1) {
				select_level = select_level >= 4 ? 1 : select_level + 1;
				update_level_text();
			}
			else {
				select_player = select_player >= PlayerName.size() - 1 ? 0 : select_player + 1;
				update();
			}
			break;
		case SDLK_KP_ENTER:
		case SDLK_RETURN:
		{
			Mix_PlayChannel(-1, ResMgr::instance()->find_audio("ui_confirm"), 0);
			if (select_game == 0) {
				LevelMgr::instance()->select_player(select_player);
				// 从高关卡直接开始时，补齐前面关卡的成长加成
				if (Player* player = LevelMgr::instance()->get_player()) {
					for (int i = 1; i < select_level; i++) {
						player->plus_max_hp(25);
						player->plus_attack(5);
					}
				}
				LevelMgr::instance()->reset_run_stats();
				if (auto* game_scene = static_cast<GameOnScene*>(SceneMgr::instance()->get_scene(SceneMgr::SceneType::GameOn))) {
					game_scene->set_level(select_level);
					game_scene->set_playtest(false);
				}
				SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
			}
			else if (select_game == 1) {
				select_level = select_level >= 4 ? 1 : select_level + 1;
				update_level_text();
			}
			else if (select_game == 2) {
				SceneMgr::instance()->switch_to(SceneMgr::SceneType::PlayingInstrution);
			}
			else if (select_game == 3) {
				SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
			}
			else if (select_game == 4) {
				SceneMgr::instance()->switch_to(SceneMgr::SceneType::Exit);
			}
			return;
		}

		}

		Mix_PlayChannel(-1, ResMgr::instance()->find_audio("ui_switch"), 0);
	}
}
void MenuScene::on_exit() {
	TTF_CloseFont(font);
	font = nullptr;
}

void MenuScene::update() {
	std::string select_player_name = PlayerName[select_player];
	animation_player = ResMgr::instance()->find_animation(select_player_name + "_Idle");
	animation_player->set_pos(window_size.x / 4 * 3, window_size.y / 10 * 7);
	Vector2 animation_size = animation_player->get_frame_size();
	animation_player->set_size(200 / animation_size.y);
	player_name.set(select_player_name, font, { window_size.x / 4 * 3 ,window_size.y / 10 * 7 + 20 });	// 角色名字
}
