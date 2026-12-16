#pragma once

#include "scene.h"
#include "text.h"
#include <string>

class SettingsScene : public Scene {
public:
	SettingsScene() = default;
	~SettingsScene() = default;
	void on_enter() override;
	void on_update(float delta) override;
	void on_render(Camera& camera) override;
	void on_input(const SDL_Event& event) override;
	void on_exit() override;

private:
	enum class Page { Main, Rebind };

	Page page = Page::Main;
	int select = 0;
	bool capture_mode = false;
	bool capture_done_this_frame = false;
	std::string message;
	float message_timer = 0.0f;
	Vector2 window_size{ 1280, 720 };

	TTF_Font* font = nullptr;
	TTF_Font* font_big = nullptr;
	Text text_title;
	Text text_row;
	Text text_hint;

	void apply_and_save();
	void adjust(int dir);
	void activate();
	void set_message(const std::string& msg);
	std::string resolution_text() const;
};
