#include "character.h"
#include "collision_mgr.h"
#include "res_mgr.h"
#include "game_config.h"
#include "particle_mgr.h"

Character::Character() {
	hit_box = CollisionMgr::instance()->creat();
	hurt_box = CollisionMgr::instance()->creat();
	block_box = CollisionMgr::instance()->creat();

	block_box->set_layer_src(CollisionLayer::Item);
	block_box->set_layer_dst(CollisionLayer::None);

    block_box->set_on_collide([&](const CollisionBox* other) {
        Vector2 my_pos = block_box->get_pos();
        Vector2 my_size = block_box->get_size();
        Vector2 other_pos = other->get_pos();
        Vector2 other_size = other->get_size();

        float overlap_x = std::min(
            my_pos.x + my_size.x / 2 - (other_pos.x - other_size.x / 2),
            other_pos.x + other_size.x / 2 - (my_pos.x - my_size.x / 2)
        );

        float overlap_y = std::min(
            my_pos.y + my_size.y / 2 - (other_pos.y - other_size.y / 2),
            other_pos.y + other_size.y / 2 - (my_pos.y - my_size.y / 2)
        );

        // 确定碰撞方向
        bool from_above = (my_pos.y + my_size.y / 2) > (other_pos.y + other_size.y / 2);
        bool from_below = (my_pos.y - my_size.y / 2) < (other_pos.y - other_size.y / 2);
        bool from_left = (my_pos.x + my_size.x / 2) > (other_pos.x + other_size.x / 2);
        bool from_right = (my_pos.x - my_size.x / 2) < (other_pos.x - other_size.x / 2);

		// 水平平滑处理
		const float SMOOTHNESS = 3.0f;
        if (overlap_x < overlap_y - SMOOTHNESS) {
            // 水平碰撞解决
            if (from_left && velocity.x < 0) {
                pos.x += overlap_x;
            }
            else if (from_right && velocity.x > 0) {
                pos.x -= overlap_x;
            }
        }
        else {
            // 垂直碰撞解决
            if (from_above && velocity.y < 0) {
                pos.y += overlap_y;
                velocity.y = 0;
            }
            else if (from_below && velocity.y > 0) {
                pos.y -= overlap_y;
                velocity.y = 0;
                on_floor = true;
            }
        }
        });

	// 每 0.3 秒最多受击一次
	timer_invulnerable_status.set_wait_time(0.3f);
	timer_invulnerable_status.set_one_shot(true);
	timer_invulnerable_status.set_on_timeout([&]() {
		is_invulnerable = false;
		});
}

Character::~Character() {
	CollisionMgr::instance()->destory(hit_box);
	CollisionMgr::instance()->destory(hurt_box);
	CollisionMgr::instance()->destory(block_box);
	for (auto& animation : animation_pool) {
		delete animation.second;
	}
}

void Character::decrease_hp(int damage) {
	// 已死亡或处于无敌状态时不再结算伤害，避免死亡后重复受击
	if (is_invulnerable || hp <= 0) return;
	int actual_damage = damage > hp ? hp : damage;
	hp = hp - damage < 0 ? 0 : hp - damage;
	hit_flash_timer = GameConfig::instance().hit_flash_time;

	if (actual_damage > 0) {
		SDL_Color color = get_damage_color();
		Vector2 box_pos = hurt_box->get_pos();
		Vector2 box_size = hurt_box->get_size();
		ParticleMgr::instance()->spawn_damage_number(
			Vector2(box_pos.x, box_pos.y - box_size.y / 2 - 10), actual_damage, color);
		ParticleMgr::instance()->spawn_hit_burst(
			Vector2(box_pos.x, box_pos.y), color, hp <= 0 ? 16 : 6);
	}

	if (hp > 0) {
		make_invulnerable();
	}
	on_hurt();
}

void Character::on_input(const SDL_Event& msg) {}

void Character::on_update(float delta) {
	if (hp <= 0) velocity.x = 0;
	if (enable_gravity) {
		velocity.y += GRAVITY * delta;
	}

	// 每帧重新判定是否站在地面，避免走下平台后仍残留 on_floor 状态
	if (enable_gravity) {
		on_floor = false;
	}

	pos += velocity * delta;

	timer_invulnerable_status.on_update(delta);
	if (hit_flash_timer > 0) {
		hit_flash_timer -= delta;
		if (hit_flash_timer < 0) hit_flash_timer = 0;
	}

	Vector2 pos_hurt_box = {
		pos.x,
		pos.y - hurt_box->get_size().y / 2
	};
	hurt_box->set_pos(pos_hurt_box);
	block_box->set_pos(pos_hurt_box);

	if (!current_animation) return;

	current_animation->set_pos(pos);
	current_animation->on_update(delta);
}

void Character::on_render(Camera& camera) {
	// 绘制动画
	if (current_animation) {
		current_animation->on_render(camera, is_facing_right);
	}

	// 受击闪白覆盖
	if (hit_flash_timer > 0) {
		Vector2 box_pos = hurt_box->get_pos();
		Vector2 box_size = hurt_box->get_size();
		SDL_Rect flash_rect{
			(int)(box_pos.x - box_size.x / 2),
			(int)(box_pos.y - box_size.y / 2),
			(int)box_size.x,
			(int)box_size.y
		};
		camera.fill_rect(&flash_rect, SDL_Color{ 255,255,255,170 });
	}
}

// 受击后
void Character::on_hurt() {

}

void Character::set_animation(const std::string& id) {
	current_animation = animation_pool[id];
	current_animation->set_interval(animation_frame_delta);
	current_animation->set_size(animation_magnification);
	current_animation->reset();
}
