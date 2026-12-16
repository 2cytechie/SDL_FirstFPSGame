#pragma once

#include "timer.h"
#include "camera.h"

#include<vector>
#include<functional>
#include<SDL_image.h>

extern const bool DEBUG;

class Animation {
public:
	enum class AnchorMode {
		Centered,					// 居中锚点
		BottomCentered				// 底部锚点
	};

public:
	Animation() {
		timer.set_one_shot(false);
		timer.set_on_timeout([&]() {
			idx_frame++;
			if (idx_frame >= frame_count) {
				idx_frame = is_loop ? 0 : frame_count - 1;
				if (!is_loop && on_finished) {
					on_finished();
				}
			}
			});
	}

	~Animation() = default;

	void load(SDL_Texture* texture, int animation_frame, SDL_Texture* flash_texture = nullptr) {
		if (this->texture) {
			SDL_DestroyTexture(this->texture);
			this->texture = nullptr;
			SDL_Log("ReLoad Texture !!! ");
		}
		if (this->flash_texture) {
			SDL_DestroyTexture(this->flash_texture);
			this->flash_texture = nullptr;
		}

		this->texture = texture;
		this->flash_texture = flash_texture;
		frame_count = animation_frame;
		timer.set_wait_time(0.15f);
		int width, height;
		SDL_QueryTexture(texture, nullptr, nullptr, &width, &height);
		frame_size.x = width / animation_frame;
		frame_size.y = height;
		size = frame_size;
	}
	void load(std::vector<SDL_Texture*> tex_list,float delta) {
		for (auto tex : animation_list) {
            SDL_DestroyTexture(tex);
		}
		animation_list.clear();
		animation_list = tex_list;
		frame_count = tex_list.size();
		timer.set_wait_time(delta);
		int width, height;
		SDL_QueryTexture(tex_list[0], nullptr, nullptr, &width, &height);
		frame_size.x = width;
		frame_size.y = height;
		size = frame_size;
	}

	Animation* copy() {
		if (texture) {
			Animation* new_animation = new Animation();
			new_animation->load(texture, frame_count, flash_texture);
			return new_animation;
		}
		if (animation_list.size() > 0) {
			Animation* new_animation = new Animation();
			new_animation->load(animation_list, timer.get_wait_time());
			return new_animation;
		}
		return nullptr;
	}

	void on_update(float delta) {
		timer.on_update(delta);
	}

	void on_render(Camera& camera, bool facing_right = true) {
		// 是否翻转图片
		SDL_RendererFlip flip = facing_right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;

		if (texture) {
			SDL_Rect rect_src;
			SDL_FRect rect_dst;
			rect_src.x = idx_frame * frame_size.x;
			rect_src.y = 0;
			rect_src.w = frame_size.x;
			rect_src.h = frame_size.y;

			rect_dst.x = (int)pos.x - size.x / 2;
			rect_dst.y = (anchor_mode == AnchorMode::Centered) ? (int)pos.y - size.y / 2 : (int)pos.y - size.y;
			rect_dst.w = size.x;
			rect_dst.h = size.y;

			if (DEBUG) {
				SDL_Color color{ 0, 255, 0, 255 };
				camera.draw_rect(&rect_dst, color);
			}

			camera.render_texture(texture, &rect_src, &rect_dst, 0, nullptr, flip);
			return;
		}

		if (animation_list.size() > 0) {
			SDL_FRect rect_dst;
			rect_dst.x = (int)pos.x - size.x / 2;
			rect_dst.y = (anchor_mode == AnchorMode::Centered) ? (int)pos.y - size.y / 2 : (int)pos.y - size.y;
			rect_dst.w = size.x;
			rect_dst.h = size.y;

			if (DEBUG) {
				SDL_Color color{ 0, 255, 0, 255 };
				camera.draw_rect(&rect_dst, color);
			}

			camera.render_texture(animation_list[idx_frame], nullptr, &rect_dst, 0, nullptr, flip);
			return;
		}
	}

	// 调色渲染：对当前帧纹理乘色（Boss 阶段区分），渲染后恢复原色
	void on_render_tinted(Camera& camera, bool facing_right, SDL_Color tint) {
		if (texture) {
			SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
			on_render(camera, facing_right);
			SDL_SetTextureColorMod(texture, 255, 255, 255);
			return;
		}
		if (!animation_list.empty()) {
			SDL_Texture* tex = animation_list[idx_frame];
			if (tex) SDL_SetTextureColorMod(tex, tint.r, tint.g, tint.b);
			on_render(camera, facing_right);
			if (tex) SDL_SetTextureColorMod(tex, 255, 255, 255);
		}
	}

	// 仅用白色 alpha 剪影纹理叠加受击闪白：不透明像素变白，透明区域不着色，半透明边缘保留
	void on_render_flash(Camera& camera, bool facing_right, Uint8 alpha) {
		if (!flash_texture || !texture || alpha == 0) return;

		SDL_RendererFlip flip = facing_right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
		SDL_Rect rect_src;
		rect_src.x = idx_frame * frame_size.x;
		rect_src.y = 0;
		rect_src.w = frame_size.x;
		rect_src.h = frame_size.y;

		SDL_FRect rect_dst;
		rect_dst.x = (int)pos.x - size.x / 2;
		rect_dst.y = (anchor_mode == AnchorMode::Centered) ? (int)pos.y - size.y / 2 : (int)pos.y - size.y;
		rect_dst.w = size.x;
		rect_dst.h = size.y;

		SDL_SetTextureBlendMode(flash_texture, SDL_BLENDMODE_BLEND);
		SDL_SetTextureAlphaMod(flash_texture, alpha);
		camera.render_texture(flash_texture, &rect_src, &rect_dst, 0, nullptr, flip);
		SDL_SetTextureAlphaMod(flash_texture, 255);
	}

	void reset() {
		timer.restart();
		idx_frame = 0;
	}

	// 锚点模式
	void set_anchor_mode(AnchorMode mode) {
		anchor_mode = mode;
	}

	void set_pos(int x,int y) {
		pos.x = x;
		pos.y = y;
	}

	void set_pos(const Vector2& pos) {
		this->pos = pos;
	}

	void set_size(const Vector2& size) {
		this->size = size;
	}

	// 等比例缩放
	void set_size(const float scale) {
		this->size = frame_size * scale;
	}

	Vector2 get_size() {
        return size;
	}

	// 是否循环播放
	void set_loop(bool flag) {
		is_loop = flag;
	}

	void set_interval(float interval) {
		timer.set_wait_time(interval);
	}

	float get_time() {
		// 整段动画播放一轮所需时间，保证攻击等状态覆盖完整动画帧
		return timer.get_wait_time() * frame_count;
	}

	void set_on_finished(std::function<void()> on_finished) {
		this->on_finished = on_finished;
	}

	Vector2 get_frame_size() {
		return frame_size;
	}

	void collect_textures(std::vector<SDL_Texture*>& out) const {
		if (texture) out.push_back(texture);
		if (flash_texture) out.push_back(flash_texture);
		for (SDL_Texture* tex : animation_list) {
			if (tex) out.push_back(tex);
		}
	}

private:
	Timer timer;
	Vector2 pos;
	Vector2 size;
	Vector2 frame_size;
	bool is_loop = true;
	size_t frame_count = 0;
	size_t idx_frame = 0;
	SDL_Texture* texture = nullptr;
	SDL_Texture* flash_texture = nullptr;						// 受击闪白用白色 alpha 剪影
	std::vector<SDL_Texture*> animation_list;					// GIF格式
	std::function<void()> on_finished;
	AnchorMode anchor_mode = AnchorMode::BottomCentered;

};
