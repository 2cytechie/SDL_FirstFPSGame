#include "camera.h"
#include "game_config.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

Camera::Camera(SDL_Renderer* renderer) {
	this->renderer = renderer;
	// 允许半透明矩形用于受击闪白/粒子等表现
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
}

Camera::~Camera() = default;

void Camera::on_update(float delta) {
	last_delta = delta;

	if (shaking_time > 0) {
		shaking_time -= delta;
		if (shaking_time > 0) {
			float ratio = shaking_time / shaking_duration;
			float strength = shaking_strength * ratio;
			shake_offset.x = (rand() % 2001 - 1000) / 1000.0f * strength;
			shake_offset.y = (rand() % 2001 - 1000) / 1000.0f * strength;
		}
		else {
			shaking_time = 0;
			shake_offset = Vector2(0, 0);
		}
	}
	else {
		shake_offset = Vector2(0, 0);
	}
}

void Camera::follow_pos(Vector2 target_pos) {
	Vector2 offset;
	offset.x = target_pos.x - window_size.x / 2;
	offset.y = target_pos.y - window_size.y * 2 / 3;
	set_pos(offset);
}

void Camera::clamp_to_bounds() {
	if (!bounds_enabled) return;
	const float view_w = window_size.x;
	const float view_h = window_size.y;

	if (bounds_max_x - bounds_min_x <= view_w) {
		pos.x = (bounds_min_x + bounds_max_x - view_w) / 2;
	}
	else {
		pos.x = std::max(bounds_min_x, std::min(pos.x, bounds_max_x - view_w));
	}

	if (bounds_max_y - bounds_min_y <= view_h) {
		pos.y = (bounds_min_y + bounds_max_y - view_h) / 2;
	}
	else {
		pos.y = std::max(bounds_min_y, std::min(pos.y, bounds_max_y - view_h));
	}
}

void Camera::follow_pos(Vector2 follow_pos, bool is_facing_right) {
	const GameConfig& cfg = GameConfig::instance();
	follow_speed = cfg.camera_follow_speed > 0 ? cfg.camera_follow_speed : 0.01f;

	if (!vertical_focus_initialized) {
		vertical_focus_y = follow_pos.y;
		vertical_focus_initialized = true;
	}
	// 垂直死区：角色在死区内上下移动时镜头不跟，越界后只移动超出部分
	float deadzone = std::max(0.0f, cfg.camera_vertical_deadzone);
	if (follow_pos.y < vertical_focus_y - deadzone) {
		vertical_focus_y = follow_pos.y + deadzone;
	}
	else if (follow_pos.y > vertical_focus_y + deadzone) {
		vertical_focus_y = follow_pos.y - deadzone;
	}

	Vector2 offset;
	offset.x = follow_pos.x - window_size.x / 2 + (is_facing_right ? cfg.camera_lookahead : -cfg.camera_lookahead);
	offset.y = vertical_focus_y - window_size.y * 2 / 3;

	if (bounds_enabled) {
		float min_offset_x = bounds_min_x;
		float max_offset_x = std::max(bounds_min_x, bounds_max_x - window_size.x);
		offset.x = (bounds_max_x - bounds_min_x <= window_size.x)
			? (bounds_min_x + bounds_max_x - window_size.x) / 2
			: std::max(min_offset_x, std::min(offset.x, max_offset_x));
		float min_offset_y = bounds_min_y;
		float max_offset_y = std::max(bounds_min_y, bounds_max_y - window_size.y);
		offset.y = (bounds_max_y - bounds_min_y <= window_size.y)
			? (bounds_min_y + bounds_max_y - window_size.y) / 2
			: std::max(min_offset_y, std::min(offset.y, max_offset_y));
	}

	Vector2 distance = offset - pos;

	// 指数平滑，保证不同帧率下手感一致
	float t = 1.0f - std::exp(-follow_speed * last_delta);
	pos += distance * t;

	if (distance.length() < 0.5f) {
		pos = offset;
	}
	clamp_to_bounds();
}

void Camera::add_shake(float strength, float duration) {
	if (strength <= 0 || duration <= 0) return;
	// 叠加时取更强的一次，避免连续受击抖动无限累积
	if (strength >= shaking_strength || shaking_time <= 0) {
		shaking_strength = strength;
		shaking_duration = duration;
		shaking_time = duration;
	}
	else {
		shaking_time = std::max(shaking_time, duration);
	}
}

void Camera::fill_rect(const SDL_Rect* rect, SDL_Color color) {
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

	SDL_Rect rect_dst = *rect;
	rect_dst.x -= (int)(pos.x + shake_offset.x);
	rect_dst.y -= (int)(pos.y + shake_offset.y);

	SDL_RenderFillRect(renderer, &rect_dst);
	SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);
}

void Camera::draw_rect(const SDL_Rect* rect, SDL_Color color) {
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

	SDL_Rect rect_dst = *rect;
	rect_dst.x -= (int)(pos.x + shake_offset.x);
	rect_dst.y -= (int)(pos.y + shake_offset.y);

	SDL_RenderDrawRect(renderer, &rect_dst);
	SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);
}

void Camera::draw_rect(const SDL_FRect* rect, SDL_Color color) {
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

	SDL_Rect rect_dst;
	rect_dst.x = rect->x - (pos.x + shake_offset.x);
	rect_dst.y = rect->y - (pos.y + shake_offset.y);
	rect_dst.w = rect->w;
	rect_dst.h = rect->h;

	SDL_RenderDrawRect(renderer, &rect_dst);
	SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);
}

void Camera::draw_text(Text* text) {
	if (!text->texture) {
		if (!text->font || text->text.empty()) return;

		SDL_Surface* surface = nullptr;
		// 创建新surface
		if (text->background_color.a == 0) {
			surface = TTF_RenderUTF8_Blended(text->font, text->text.c_str(), text->color);
		}
		else {
			surface = TTF_RenderUTF8_Shaded(text->font, text->text.c_str(), text->color, text->background_color);
		}

		if (!surface) {
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "表面创建失败: %s", TTF_GetError());
			return;
		}

		text->size.x = surface->w, text->size.y = surface->h;
		text->texture = SDL_CreateTextureFromSurface(renderer, surface);
		SDL_FreeSurface(surface);
	}

	SDL_FRect rect_dst;
	switch (text->type) {
	case Text::TextType::Center:
		rect_dst.x = text->position.x - text->size.x / 2;
		rect_dst.y = text->position.y - text->size.y / 2;
		break;
	case Text::TextType::Left:
		rect_dst.x = text->position.x;
		rect_dst.y = text->position.y - text->size.y / 2;
		break;
	case Text::TextType::Right:
		rect_dst.x = text->position.x - text->size.x;
		rect_dst.y = text->position.y - text->size.y;
		break;
	}
	rect_dst.w = text->size.x;
	rect_dst.h = text->size.y;

	render_texture(text->texture, nullptr, &rect_dst, 0, nullptr);
}

void Camera::render_texture(SDL_Texture* texture, const SDL_Rect* rect_src, const SDL_FRect* rect_dst, 
	double angle, const SDL_FPoint* center, SDL_RendererFlip flip) const {
	SDL_FRect rect_dst_win = *rect_dst;
	rect_dst_win.x -= (pos.x + shake_offset.x);
	rect_dst_win.y -= (pos.y + shake_offset.y);

	SDL_RenderCopyExF(renderer, texture, rect_src, &rect_dst_win, angle, center, flip);
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
