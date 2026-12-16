#pragma once

#include "scene.h"
#include "level.h"
#include "text.h"

class GameOnScene : public Scene {
public:
	GameOnScene();
	~GameOnScene();
	void on_enter();
	void on_update(float delta);
	void on_render(Camera& camera);
	void on_input(const SDL_Event& msg);
	void on_exit();

	void set_level(int n) { level_num = n; }
	void set_playtest(bool flag) { playtest = flag; }
	bool is_playtest() const { return playtest; }
	bool is_paused() const { return paused; }

private:
	int level_num = 1;
	bool playtest = false;		// 从编辑器进入的试玩模式
	bool paused = false;		// 暂停菜单
	int pause_select = 0;
	Vector2 window_size{ 1280, 720 };
	TTF_Font* pause_font_big = nullptr;
	TTF_Font* pause_font = nullptr;
	Text pause_title;
	Text pause_resume;
	Text pause_menu;
	Text pause_hint;

	void render_pause_overlay(Camera& camera);
};
