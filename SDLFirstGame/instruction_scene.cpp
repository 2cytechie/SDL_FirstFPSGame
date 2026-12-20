#include "instruction_scene.h"
#include "scene_mgr.h"
#include "res_mgr.h"
#include "character_name.h"
#include "input_mgr.h"

InstructionScene::InstructionScene() = default;

InstructionScene::~InstructionScene() = default;

void InstructionScene::on_enter() {
	font_max = TTF_OpenFont("resources/IPix.ttf", 40);
	font = TTF_OpenFont("resources/IPix.ttf", 26);
	font_min = TTF_OpenFont("resources/IPix.ttf", 20);

	InputManager* input = InputManager::instance();
	std::string left_key = input->binding_display(InputManager::Action::Left);
	std::string right_key = input->binding_display(InputManager::Action::Right);
	std::string jump_key = input->binding_display(InputManager::Action::Jump);
	std::string dash_key = input->binding_display(InputManager::Action::Dash);
	std::string attack_key = input->binding_display(InputManager::Action::Attack);
	std::string skill_key = input->binding_display(InputManager::Action::Skill);
	std::string pause_key = input->binding_display(InputManager::Action::Pause);

	instructions.clear();
	instructions.push_back(Text(u8"Enter / Esc / 手柄A或B / 鼠标 返回菜单", font, { 50, 38 }, Text::TextType::Left, { 200,20,20,255 }));
	instructions.push_back(Text(u8"游戏玩法与操作说明:", font_max, { 50, 92 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  移动:    " + left_key + "/" + right_key + u8" 或 ←/→（手柄左摇杆/十字键）", font_min, { 50, 152 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  跳跃:    " + jump_key + u8"/空格/↑（手柄 A）", font_min, { 50, 188 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  冲刺:    " + dash_key + u8"/Shift/↓（手柄 B）", font_min, { 50, 224 }, Text::TextType::Left));
	std::string attack_line = u8"  攻击:    鼠标左键（近战连段）";
	if (input->get_binding(InputManager::Action::Attack) != 0) {
		attack_line += u8" 或 " + attack_key;
	}
	attack_line += u8"  手柄 X";
	instructions.push_back(Text(attack_line, font_min, { 50, 260 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  技能:    " + skill_key + u8"（角色专属主动技能，HUD 显示冷却）  手柄 Y", font_min, { 50, 296 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  暂停:    " + pause_key + u8"（暂停 / 继续 / 返回主菜单）  手柄 Start", font_min, { 50, 332 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  增益:    拾取关卡中的药剂，立即获得限时增益（HUD 显示剩余时间）", font_min, { 50, 368 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  目标:    完成每关目标（击杀数/抵达出口/Boss）后过关，结算页给评分", font_min, { 50, 404 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  结算:    记录用时、击杀、受伤，按评分规则给出 S/A/B/C 评级", font_min, { 50, 440 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  设置:    主菜单可调分辨率/全屏/VSync/音乐音效音量，并可重绑定键位", font_min, { 50, 476 }, Text::TextType::Left));
	instructions.push_back(Text(u8"  手柄:    SDL_GameController，菜单与游戏内同时支持键鼠和手柄", font_min, { 50, 512 }, Text::TextType::Left));

	instructions.push_back(Text(u8"制作人名单:", font, { 50, 580 }, Text::TextType::Left));
	instructions.push_back(Text(u8"2cytechie", font_min, { 50, 620 }, Text::TextType::Left));
	instructions.push_back(Text(u8"github:  https://github.com/2cytechie/SDL_FirstFPSGame", font_min, { 50, 656 }, Text::TextType::Left));

	update();
}

void InstructionScene::on_update(float delta) {
	attack_animation->on_update(delta);

	InputManager* input = InputManager::instance();
	if (input->menu_left_just()) {
		select_player = select_player <= 0 ? (int)PlayerName.size() - 1 : select_player - 1;
		update();
	}
	else if (input->menu_right_just()) {
		select_player = select_player >= (int)PlayerName.size() - 1 ? 0 : select_player + 1;
		update();
	}
	if (input->menu_confirm_just() || input->menu_back_just() || input->mouse_just_clicked()) {
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::Menu);
		return;
	}
	(void)delta;
}

void InstructionScene::on_render(Camera& camera) {
	camera.reset();
	// 背景
	SDL_Color bg_color{ 135, 206, 235, 255 };
	SDL_Rect rect{ 0,0,1280,720 };
	camera.fill_rect(&rect, bg_color);

	for (auto& ins : instructions) {
		camera.draw_text(&ins);
	}
	attack_animation->on_render(camera);
	camera.draw_text(&player_name);
}

void InstructionScene::on_input(const SDL_Event& msg) {
	(void)msg;
}

void InstructionScene::on_exit() {
	instructions.clear();
	TTF_CloseFont(font_min);
	TTF_CloseFont(font);
	TTF_CloseFont(font_max);
	font_min = nullptr;
	font = nullptr;
	font_max = nullptr;
}

void InstructionScene::update() {
	std::string attack_player_name = PlayerName[select_player];
	attack_animation = ResMgr::instance()->find_animation(attack_player_name + "_Attack");
	attack_animation->set_pos(window_size.x / 4 * 3, window_size.y / 10 * 6);
	attack_animation->set_size(200 / attack_animation->get_frame_size().y);
	player_name.set(attack_player_name, font, { window_size.x / 4 * 3 ,window_size.y / 10 * 6 + 30 });
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
