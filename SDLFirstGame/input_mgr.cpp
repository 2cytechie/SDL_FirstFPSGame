#include "input_mgr.h"
#include "game_config.h"

#include <initializer_list>

extern const bool DEBUG;

InputManager* InputManager::instance() {
	static InputManager manager;
	return &manager;
}

const char* InputManager::action_label(Action a) {
	switch (a) {
	case Action::Left: return u8"左移";
	case Action::Right: return u8"右移";
	case Action::Jump: return u8"跳跃";
	case Action::Dash: return u8"冲刺";
	case Action::Attack: return u8"攻击(键盘附加)";
	case Action::Skill: return u8"技能";
	case Action::Pause: return u8"暂停";
	default: return u8"动作";
	}
}

void InputManager::init() {
	load_bindings();
	held_state.fill(false);
	prev_held.fill(false);
	just_state.fill(false);
	keys_held.clear();
	keys_just.clear();
	mouse_left_held = false;
	mouse_left_edge = false;
	open_first_controller();
}

void InputManager::shutdown() {
	close_controller();
}

void InputManager::load_bindings() {
	const GameConfig& cfg = GameConfig::instance();
	auto parse = [](const std::string& name, SDL_Keycode fallback) {
		if (name.empty()) return (SDL_Keycode)0;
		SDL_Keycode key = SDL_GetKeyFromName(name.c_str());
		if (key == SDLK_UNKNOWN) return fallback;
		return key;
	};
	bindings[(size_t)Action::Left] = parse(cfg.key_left, SDLK_a);
	bindings[(size_t)Action::Right] = parse(cfg.key_right, SDLK_d);
	bindings[(size_t)Action::Jump] = parse(cfg.key_jump, SDLK_w);
	bindings[(size_t)Action::Dash] = parse(cfg.key_dash, SDLK_s);
	bindings[(size_t)Action::Attack] = parse(cfg.key_attack, (SDL_Keycode)0);
	bindings[(size_t)Action::Skill] = parse(cfg.key_skill, SDLK_e);
	bindings[(size_t)Action::Pause] = parse(cfg.key_pause, SDLK_ESCAPE);
}

void InputManager::sync_bindings_to_config() {
	GameConfig& cfg = GameConfig::instance();
	auto name_of = [](SDL_Keycode key) -> std::string {
		if (key == 0) return "";
		const char* n = SDL_GetKeyName(key);
		return n ? std::string(n) : std::string();
	};
	cfg.key_left = name_of(bindings[(size_t)Action::Left]);
	cfg.key_right = name_of(bindings[(size_t)Action::Right]);
	cfg.key_jump = name_of(bindings[(size_t)Action::Jump]);
	cfg.key_dash = name_of(bindings[(size_t)Action::Dash]);
	cfg.key_attack = name_of(bindings[(size_t)Action::Attack]);
	cfg.key_skill = name_of(bindings[(size_t)Action::Skill]);
	cfg.key_pause = name_of(bindings[(size_t)Action::Pause]);
}

SDL_Keycode InputManager::get_binding(Action a) const {
	return bindings[(size_t)a];
}

std::string InputManager::binding_display(Action a) const {
	SDL_Keycode key = bindings[(size_t)a];
	if (key == 0) {
		return a == Action::Attack ? std::string(u8"未绑定(鼠标左键)") : std::string(u8"未绑定");
	}
	const char* name = SDL_GetKeyName(key);
	return name ? std::string(name) : std::string(u8"未绑定");
}

std::string InputManager::rebind(Action a, SDL_Keycode key) {
	if (key == SDLK_UNKNOWN) return std::string(u8"无效按键");
	for (size_t i = 0; i < bindings.size(); i++) {
		if (i == (size_t)a) continue;
		if (key != 0 && bindings[i] == key) {
			return std::string(u8"该按键已被「") + action_label((Action)i) + u8"」占用";
		}
	}
	bindings[(size_t)a] = key;
	return std::string();
}

void InputManager::open_first_controller() {
	if (controller) return;
	int count = SDL_NumJoysticks();
	for (int i = 0; i < count; i++) {
		if (!SDL_IsGameController(i)) continue;
		controller = SDL_GameControllerOpen(i);
		if (controller) {
			controller_id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
			if (DEBUG) SDL_Log("GameController connected: %s", SDL_GameControllerName(controller));
			return;
		}
	}
}

void InputManager::close_controller() {
	if (controller) {
		SDL_GameControllerClose(controller);
		controller = nullptr;
		controller_id = -1;
	}
}

void InputManager::process_event(const SDL_Event& event) {
	switch (event.type) {
	case SDL_KEYDOWN:
		if (!event.key.repeat) {
			keys_held.insert(event.key.keysym.sym);
			keys_just.insert(event.key.keysym.sym);
		}
		break;
	case SDL_KEYUP:
		keys_held.erase(event.key.keysym.sym);
		break;
	case SDL_MOUSEMOTION:
		mouse_x = event.motion.x;
		mouse_y = event.motion.y;
		break;
	case SDL_MOUSEBUTTONDOWN:
		if (event.button.button == SDL_BUTTON_LEFT) {
			mouse_left_held = true;
			mouse_left_edge = true;
			mouse_x = event.button.x;
			mouse_y = event.button.y;
		}
		break;
	case SDL_MOUSEBUTTONUP:
		if (event.button.button == SDL_BUTTON_LEFT) {
			mouse_left_held = false;
		}
		break;
	case SDL_WINDOWEVENT:
		if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
			event.window.event == SDL_WINDOWEVENT_HIDDEN) {
			keys_held.clear();
			mouse_left_held = false;
			for (auto& b : held_state) b = false;
		}
		break;
	case SDL_CONTROLLERDEVICEADDED:
		if (!controller) {
			controller = SDL_GameControllerOpen(event.cdevice.which);
			if (controller) {
				controller_id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
			}
		}
		break;
	case SDL_CONTROLLERDEVICEREMOVED:
		if (controller && event.cdevice.which == controller_id) {
			close_controller();
		}
		break;
	default:
		break;
	}
}

bool InputManager::is_key_just(SDL_Keycode key) const {
	return keys_just.find(key) != keys_just.end();
}

void InputManager::update() {
	bool ctrl_left = false, ctrl_right = false, ctrl_up = false, ctrl_down = false;
	bool ctrl_jump = false, ctrl_dash = false, ctrl_attack = false, ctrl_skill = false, ctrl_pause = false;
	bool ctrl_confirm = false, ctrl_back = false;

	if (controller) {
		auto btn = [&](SDL_GameControllerButton b) {
			return SDL_GameControllerGetButton(controller, b) != 0;
		};
		Sint16 ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
		Sint16 ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
		const Sint16 DEAD = 16000;
		ctrl_left = btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -DEAD;
		ctrl_right = btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > DEAD;
		ctrl_up = btn(SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -DEAD;
		ctrl_down = btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > DEAD;
		ctrl_jump = btn(SDL_CONTROLLER_BUTTON_A);
		ctrl_dash = btn(SDL_CONTROLLER_BUTTON_B);
		ctrl_attack = btn(SDL_CONTROLLER_BUTTON_X);
		ctrl_skill = btn(SDL_CONTROLLER_BUTTON_Y);
		ctrl_pause = btn(SDL_CONTROLLER_BUTTON_START);
		ctrl_confirm = btn(SDL_CONTROLLER_BUTTON_A);
		ctrl_back = btn(SDL_CONTROLLER_BUTTON_B);
	}

	auto key_down = [&](SDL_Keycode k) {
		return k != 0 && keys_held.find(k) != keys_held.end();
	};
	auto any_key_down = [&](std::initializer_list<SDL_Keycode> keys) {
		for (SDL_Keycode k : keys) {
			if (key_down(k)) return true;
		}
		return false;
	};

	std::array<bool, (size_t)Action::Count> current{};
	current[(size_t)Action::Left] = key_down(bindings[(size_t)Action::Left]) || any_key_down({ SDLK_LEFT }) || ctrl_left;
	current[(size_t)Action::Right] = key_down(bindings[(size_t)Action::Right]) || any_key_down({ SDLK_RIGHT }) || ctrl_right;
	current[(size_t)Action::Jump] = key_down(bindings[(size_t)Action::Jump]) || any_key_down({ SDLK_SPACE, SDLK_UP }) || ctrl_jump;
	current[(size_t)Action::Dash] = key_down(bindings[(size_t)Action::Dash]) || any_key_down({ SDLK_DOWN, SDLK_LSHIFT, SDLK_RSHIFT }) || ctrl_dash;
	current[(size_t)Action::Attack] = key_down(bindings[(size_t)Action::Attack]) || mouse_left_held || ctrl_attack;
	current[(size_t)Action::Skill] = key_down(bindings[(size_t)Action::Skill]) || ctrl_skill;
	current[(size_t)Action::Pause] = key_down(bindings[(size_t)Action::Pause]) || ctrl_pause;

	for (size_t i = 0; i < current.size(); i++) {
		just_state[i] = current[i] && !prev_held[i];
		held_state[i] = current[i];
		prev_held[i] = current[i];
	}

	bool up = any_key_down({ SDLK_w, SDLK_UP }) || ctrl_up;
	bool down = any_key_down({ SDLK_s, SDLK_DOWN }) || ctrl_down;
	bool left = any_key_down({ SDLK_a, SDLK_LEFT }) || ctrl_left;
	bool right = any_key_down({ SDLK_d, SDLK_RIGHT }) || ctrl_right;
	bool confirm = any_key_down({ SDLK_RETURN, SDLK_KP_ENTER, SDLK_SPACE }) || ctrl_confirm;
	bool back = any_key_down({ SDLK_ESCAPE }) || ctrl_back;

	menu_up_edge = up && !prev_menu_up;
	menu_down_edge = down && !prev_menu_down;
	menu_left_edge = left && !prev_menu_left;
	menu_right_edge = right && !prev_menu_right;
	menu_confirm_edge = confirm && !prev_confirm;
	menu_back_edge = back && !prev_back;
	prev_menu_up = up;
	prev_menu_down = down;
	prev_menu_left = left;
	prev_menu_right = right;
	prev_confirm = confirm;
	prev_back = back;
}

void InputManager::end_frame() {
	just_state.fill(false);
	keys_just.clear();
	mouse_left_edge = false;
	menu_up_edge = false;
	menu_down_edge = false;
	menu_left_edge = false;
	menu_right_edge = false;
	menu_confirm_edge = false;
	menu_back_edge = false;
}

void InputManager::consume_all() {
	end_frame();
}

bool InputManager::held(Action a) const {
	return held_state[(size_t)a];
}

bool InputManager::just(Action a) const {
	return just_state[(size_t)a];
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
