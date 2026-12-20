#include "settings_scene.h"
#include "scene_mgr.h"
#include "res_mgr.h"
#include "game_config.h"
#include "input_mgr.h"
#include "window_mgr.h"

#include <algorithm>
#include <cmath>

namespace {
	const int MAIN_ROWS = 7;
	const int REBIND_ROWS = 8;

	int row_y(int index) {
		return 150 + index * 46;
	}
}

void SettingsScene::on_enter() {
	page = Page::Main;
	select = 0;
	capture_mode = false;
	capture_done_this_frame = false;
	message.clear();
	message_timer = 0.0f;
	font = TTF_OpenFont("resources/IPix.ttf", 24);
	font_big = TTF_OpenFont("resources/IPix.ttf", 44);
}

void SettingsScene::on_exit() {
	if (font) TTF_CloseFont(font);
	if (font_big) TTF_CloseFont(font_big);
	font = nullptr;
	font_big = nullptr;
}

void SettingsScene::set_message(const std::string& msg) {
	message = msg;
	message_timer = 2.2f;
}

std::string SettingsScene::resolution_text() const {
	const GameConfig& cfg = GameConfig::instance();
	return std::to_string(cfg.window_width) + " x " + std::to_string(cfg.window_height);
}

void SettingsScene::apply_and_save() {
	InputManager::instance()->sync_bindings_to_config();
	GameConfig::instance().save("resources/config.json");
	WindowMgr::instance().apply_display();
}

void SettingsScene::adjust(int dir) {
	GameConfig& cfg = GameConfig::instance();
	if (page == Page::Main) {
		switch (select) {
		case 0: {
			// 分辨率切换到下一档
			int count = (int)cfg.window_resolutions.size();
			if (count > 0) {
				int current = 0;
				for (int i = 0; i < count; i++) {
					if (cfg.window_resolutions[i].size() >= 2 &&
						cfg.window_resolutions[i][0] == cfg.window_width &&
						cfg.window_resolutions[i][1] == cfg.window_height) {
						current = i;
						break;
					}
				}
				int next = (current + dir + count) % count;
				if (cfg.window_resolutions[next].size() >= 2) {
					cfg.window_width = cfg.window_resolutions[next][0];
					cfg.window_height = cfg.window_resolutions[next][1];
					WindowMgr::instance().apply_display();
				}
			}
			break;
		}
		case 1:
			cfg.fullscreen = !cfg.fullscreen;
			WindowMgr::instance().apply_display();
			break;
		case 2:
			cfg.vsync = !cfg.vsync;
			WindowMgr::instance().apply_display();
			break;
		case 3:
			cfg.music_volume = std::max(0, std::min(100, cfg.music_volume + dir * std::max(1, cfg.volume_step)));
			ResMgr::instance()->set_music_volume(cfg.music_volume);
			break;
		case 4:
			cfg.sfx_volume = std::max(0, std::min(100, cfg.sfx_volume + dir * std::max(1, cfg.volume_step)));
			ResMgr::instance()->set_sfx_volume(cfg.sfx_volume);
			ResMgr::instance()->play_sfx("ui_switch");
			break;
		default:
			break;
		}
	}
}

void SettingsScene::activate() {
	ResMgr::instance()->play_sfx("ui_confirm");
	if (page == Page::Main) {
		switch (select) {
		case 0:
		case 1:
		case 2:
			adjust(1);
			break;
		case 3:
		case 4:
			adjust(1);
			break;
		case 5:
			page = Page::Rebind;
			select = 0;
			capture_mode = false;
			break;
		case 6:
			apply_and_save();
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
			break;
		default:
			break;
		}
	}
	else {
		if (select >= 0 && select < (int)InputManager::Action::Count) {
			capture_mode = true;
			message = u8"请按下新按键（Esc 取消）";
			message_timer = 999.0f;
		}
		else if (select == REBIND_ROWS - 1) {
			page = Page::Main;
			select = 5;
			capture_mode = false;
		}
	}
}

void SettingsScene::on_input(const SDL_Event& event) {
	if (!capture_mode) return;
	if (event.type != SDL_KEYDOWN || event.key.repeat) return;
	SDL_Keycode key = event.key.keysym.sym;
	capture_mode = false;
	capture_done_this_frame = true;
	if (key == SDLK_ESCAPE) {
		set_message(u8"已取消重绑定");
		return;
	}
	auto action = static_cast<InputManager::Action>(select);
	std::string error = InputManager::instance()->rebind(action, key);
	if (error.empty()) {
		InputManager::instance()->sync_bindings_to_config();
		set_message(u8"绑定成功: " + std::string(InputManager::action_label(action)) + u8" -> " + InputManager::instance()->binding_display(action));
	}
	else {
		set_message(error);
	}
}

void SettingsScene::on_update(float delta) {
	if (message_timer > 0.0f) {
		message_timer -= delta;
		if (message_timer < 0.0f) message_timer = 0.0f;
	}
	if (capture_done_this_frame) {
		capture_done_this_frame = false;
		InputManager::instance()->consume_all();
		return;
	}
	if (capture_mode) return;

	InputManager* input = InputManager::instance();
	if (page == Page::Main) {
		if (input->menu_up_just()) {
			select = (select + MAIN_ROWS - 1) % MAIN_ROWS;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_down_just()) {
			select = (select + 1) % MAIN_ROWS;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_left_just()) {
			adjust(-1);
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_right_just()) {
			adjust(1);
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_confirm_just()) {
			activate();
		}
		else if (input->menu_back_just()) {
			apply_and_save();
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
			return;
		}

		// 鼠标点击：左右值区域调整，点击行本体选择/激活
		if (input->mouse_just_clicked()) {
			Vector2 m = input->mouse_pos();
			for (int i = 0; i < MAIN_ROWS; i++) {
				int y = row_y(i);
				if (m.y >= y - 22 && m.y <= y + 18) {
					select = i;
					if (i <= 4) {
						if (m.x >= 820 && m.x <= 880) adjust(1);
						else if (m.x >= 220 && m.x <= 270) adjust(-1);
						else if (i == 0 || i == 1 || i == 2) adjust(1);
						ResMgr::instance()->play_sfx("ui_switch");
					}
					else {
						activate();
					}
					break;
				}
			}
		}
	}
	else {
		if (input->menu_up_just()) {
			select = (select + REBIND_ROWS - 1) % REBIND_ROWS;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_down_just()) {
			select = (select + 1) % REBIND_ROWS;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		else if (input->menu_confirm_just()) {
			activate();
		}
		else if (input->menu_back_just()) {
			page = Page::Main;
			select = 5;
			capture_mode = false;
			ResMgr::instance()->play_sfx("ui_switch");
		}
		if (input->mouse_just_clicked()) {
			Vector2 m = input->mouse_pos();
			for (int i = 0; i < REBIND_ROWS; i++) {
				int y = row_y(i);
				if (m.y >= y - 22 && m.y <= y + 18) {
					select = i;
					activate();
					break;
				}
			}
		}
	}
	(void)delta;
}

void SettingsScene::on_render(Camera& camera) {
	camera.reset();
	SDL_Rect bg{ 0, 0, 1280, 720 };
	camera.fill_rect(&bg, SDL_Color{ 24, 34, 52, 255 });

	text_title.set(page == Page::Main ? u8"设置" : u8"键位重绑定", font_big,
		{ window_size.x / 2, 70 }, Text::TextType::Center, SDL_Color{ 255, 235, 180, 255 });
	camera.draw_text(&text_title);

	const GameConfig& cfg = GameConfig::instance();
	InputManager* input = InputManager::instance();
	int rows = (page == Page::Main) ? MAIN_ROWS : REBIND_ROWS;
	for (int i = 0; i < rows; i++) {
		std::string line;
		if (page == Page::Main) {
			switch (i) {
			case 0: line = u8"分辨率:        < " + resolution_text() + u8" >"; break;
			case 1: line = u8"全屏:          < " + std::string(cfg.fullscreen ? u8"开" : u8"关") + u8" >"; break;
			case 2: line = u8"垂直同步(VSync): < " + std::string(cfg.vsync ? u8"开" : u8"关") + u8" >"; break;
			case 3: line = u8"音乐音量:      < " + std::to_string(cfg.music_volume) + u8" >"; break;
			case 4: line = u8"音效音量:      < " + std::to_string(cfg.sfx_volume) + u8" >"; break;
			case 5: line = u8"键位重绑定     >"; break;
			case 6: line = u8"保存并返回主菜单"; break;
			default: break;
			}
		}
		else {
			if (i < (int)InputManager::Action::Count) {
				auto action = static_cast<InputManager::Action>(i);
				line = std::string(InputManager::action_label(action)) + u8":   ";
				if (capture_mode && select == i) {
					line += u8"< 按下新按键... >";
				}
				else {
					line += u8"< " + input->binding_display(action) + u8" >";
				}
			}
			else {
				line = u8"返回";
			}
		}
		std::string prefix = (select == i) ? u8"> " : u8"  ";
		SDL_Color color = (select == i) ? SDL_Color{ 255, 235, 120, 255 } : SDL_Color{ 220, 230, 245, 255 };
		text_row.set((prefix + line).c_str(), font, Vector2(260, row_y(i)),
			Text::TextType::Left, color);
		camera.draw_text(&text_row);

		// 鼠标可点击提示：音量/分辨率等值区域箭头
	}

	if (!message.empty() && (message_timer > 0.0f || capture_mode)) {
		text_hint.set(message.c_str(), font, Vector2(window_size.x / 2, 590),
			Text::TextType::Center, SDL_Color{ 160, 255, 180, 255 });
		camera.draw_text(&text_hint);
	}

	std::string hint = (page == Page::Main)
		? u8"↑↓/W S 选择    ←→/A D 调整    Enter/手柄A 确认    Esc/手柄B 保存返回    鼠标点击可调整"
		: u8"↑↓ 选择    Enter/手柄A 绑定    Esc/手柄B 返回    绑定时按 Esc 取消";
	text_hint.set(hint.c_str(), font, Vector2(window_size.x / 2, window_size.y - 40),
		Text::TextType::Center, SDL_Color{ 180, 200, 225, 255 });
	camera.draw_text(&text_hint);
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
