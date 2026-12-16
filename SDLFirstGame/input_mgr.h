#pragma once

#include <SDL.h>
#include <array>
#include <string>
#include <unordered_set>
#include "vector2.h"

// 统一输入管理：键盘（可重绑定）、鼠标与 SDL_GameController 手柄
class InputManager {
public:
	enum class Action {
		Left = 0,
		Right,
		Jump,
		Dash,
		Attack,
		Skill,
		Pause,
		Count
	};

	static InputManager* instance();

	void init();
	void shutdown();
	void process_event(const SDL_Event& event);
	void update();
	void end_frame();
	void consume_all();

	bool held(Action a) const;
	bool just(Action a) const;

	bool menu_up_just() const { return menu_up_edge; }
	bool menu_down_just() const { return menu_down_edge; }
	bool menu_left_just() const { return menu_left_edge; }
	bool menu_right_just() const { return menu_right_edge; }
	bool menu_confirm_just() const { return menu_confirm_edge; }
	bool menu_back_just() const { return menu_back_edge; }
	bool mouse_just_clicked() const { return mouse_left_edge; }
	Vector2 mouse_pos() const { return Vector2(mouse_x, mouse_y); }

	bool is_key_just(SDL_Keycode key) const;
	bool has_controller() const { return controller != nullptr; }

	SDL_Keycode get_binding(Action a) const;
	std::string binding_display(Action a) const;
	// 返回空字符串表示成功，否则为失败原因（按键冲突）
	std::string rebind(Action a, SDL_Keycode key);
	void load_bindings();
	void sync_bindings_to_config();

	static const char* action_label(Action a);

private:
	InputManager() = default;
	~InputManager() = default;

	void open_first_controller();
	void close_controller();

	std::array<SDL_Keycode, (size_t)Action::Count> bindings{};
	std::array<bool, (size_t)Action::Count> held_state{};
	std::array<bool, (size_t)Action::Count> prev_held{};
	std::array<bool, (size_t)Action::Count> just_state{};

	std::unordered_set<SDL_Keycode> keys_held;
	std::unordered_set<SDL_Keycode> keys_just;

	bool mouse_left_held = false;
	bool mouse_left_edge = false;
	int mouse_x = 0;
	int mouse_y = 0;

	SDL_GameController* controller = nullptr;
	SDL_JoystickID controller_id = -1;

	bool prev_menu_up = false;
	bool prev_menu_down = false;
	bool prev_menu_left = false;
	bool prev_menu_right = false;
	bool prev_confirm = false;
	bool prev_back = false;
	bool menu_up_edge = false;
	bool menu_down_edge = false;
	bool menu_left_edge = false;
	bool menu_right_edge = false;
	bool menu_confirm_edge = false;
	bool menu_back_edge = false;
};
