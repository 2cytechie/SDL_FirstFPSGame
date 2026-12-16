#pragma once

#include "scene.h"
#include "text.h"

class VictoryScene : public Scene {
public:
	VictoryScene() = default;
	~VictoryScene() = default;
	void on_enter();
	void on_update(float delta);
	void on_render(Camera& camera);
	void on_input(const SDL_Event& msg);
	void on_exit();

private:
	Vector2 window_size{ 1280,720 };
	Text title;
	Text objective_text;
	Text time_text;
	Text kill_text;
	Text damage_text;
	Text score_text;
	Text rank_text;
	Text hint;
	TTF_Font* font_max = nullptr;
	TTF_Font* font = nullptr;
	TTF_Font* font_small = nullptr;
};
