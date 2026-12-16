#pragma once

#include <SDL.h>

// 窗口/渲染器显示设置应用（分辨率、全屏、垂直同步），UI 固定 1280x720 逻辑分辨率
class WindowMgr {
public:
	static WindowMgr& instance();

	void init(SDL_Window* w, SDL_Renderer* r);
	void apply_display();
	bool is_vsync_applied() const { return vsync_applied; }

	SDL_Window* get_window() const { return window; }
	SDL_Renderer* get_renderer() const { return renderer; }

private:
	WindowMgr() = default;
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	bool vsync_applied = false;
};
