#include "window_mgr.h"
#include "game_config.h"

WindowMgr& WindowMgr::instance() {
	static WindowMgr mgr;
	return mgr;
}

void WindowMgr::init(SDL_Window* w, SDL_Renderer* r) {
	window = w;
	renderer = r;
	if (renderer) {
		// 所有场景/UI 按 1280x720 布局，物理窗口变化时由逻辑分辨率等比缩放
		SDL_RenderSetLogicalSize(renderer, 1280, 720);
	}
	apply_display();
}

void WindowMgr::apply_display() {
	const GameConfig& cfg = GameConfig::instance();
	if (!window || !renderer) return;

	if (cfg.fullscreen) {
		SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
	}
	else {
		SDL_SetWindowFullscreen(window, 0);
		int w = cfg.window_width > 320 ? cfg.window_width : 1280;
		int h = cfg.window_height > 180 ? cfg.window_height : 720;
		SDL_SetWindowSize(window, w, h);
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	}

	SDL_RenderSetLogicalSize(renderer, 1280, 720);

	bool applied = false;
#if SDL_VERSION_ATLEAST(2, 0, 18)
	applied = SDL_RenderSetVSync(renderer, cfg.vsync ? 1 : 0) == 0;
#else
	applied = false;
#endif
	vsync_applied = applied;
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
