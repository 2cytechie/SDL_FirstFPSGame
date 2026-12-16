#pragma once

#include "timer.h"
#include "text.h"
#include "vector2.h"

#include<SDL.h>

class Camera {
public:
	Camera(SDL_Renderer* renderer);

	~Camera();

	void set_pos(Vector2 new_pos) {
		pos = new_pos;
	}

	const Vector2& get_pos()const {
		return pos;
	}

	const Vector2& get_shake_offset()const {
		return shake_offset;
	}

	void reset() {
		pos.x = 0;
		pos.y = 0;
		shake_offset = Vector2(0, 0);
		shaking_time = 0;
		vertical_focus_initialized = false;
	}

	// 关卡摄像机边界（世界坐标）
	void set_bounds(float min_x, float min_y, float max_x, float max_y) {
		bounds_enabled = true;
		bounds_min_x = min_x;
		bounds_min_y = min_y;
		bounds_max_x = max_x;
		bounds_max_y = max_y;
	}

	void clear_bounds() {
		bounds_enabled = false;
	}

	// 视锥裁剪：判断世界矩形是否与摄像机可见区域相交
	bool is_rect_visible(const Vector2& center, const Vector2& size, float margin = 64.0f) const {
		float left = pos.x - margin;
		float top = pos.y - margin;
		float right = pos.x + window_size.x + margin;
		float bottom = pos.y + window_size.y + margin;
		return center.x + size.x / 2 >= left && center.x - size.x / 2 <= right &&
			center.y + size.y / 2 >= top && center.y - size.y / 2 <= bottom;
	}

	void set_window_size(Vector2 size) {
		window_size = size;
	}

	const Vector2& get_window_size()const {
		return window_size;
	}

	void on_update(float delta);
	// 跟随点
	void follow_pos(Vector2 target_pos);
	void follow_pos(Vector2 follow_pos,bool is_facing_right);
	// 屏幕震动
	void add_shake(float strength, float duration = 0.22f);
	// 绘制矩形
	void fill_rect(const SDL_Rect* rect, SDL_Color color);
	// 绘制矩形框
	void draw_rect(const SDL_FRect* rect, SDL_Color color);
	void draw_rect(const SDL_Rect* rect, SDL_Color color);
	// 绘制文本
	void draw_text(Text* text);
	void render_texture(SDL_Texture* texture, const SDL_Rect* rect_src, const SDL_FRect* rect_dst, 
		double angle, const SDL_FPoint* center, SDL_RendererFlip flip = SDL_RendererFlip::SDL_FLIP_NONE) const;


public:
	Vector2 window_size{ 1280,720 };		// 窗口大小

	SDL_Renderer* renderer;					// 
	Vector2 pos;							// 摄像机位置
	float follow_speed = 12.0f;				// 摄像机跟随速度（与帧率无关）
	float last_delta = 1.0f / 144.0f;		// 上一帧耗时
	float shaking_strength = 0;				// 当前抖动幅度
	float shaking_duration = 0;				// 抖动总时长
	float shaking_time = 0;					// 剩余抖动时间
	Vector2 shake_offset;					// 当前抖动偏移
	bool vertical_focus_initialized = false;	// 垂直死区焦点是否已初始化
	float vertical_focus_y = 0.0f;				// 垂直死区跟踪焦点
	bool bounds_enabled = false;				// 是否启用关卡边界
	float bounds_min_x = 0.0f;
	float bounds_min_y = 0.0f;
	float bounds_max_x = 0.0f;
	float bounds_max_y = 0.0f;

private:
	void clamp_to_bounds();
};

