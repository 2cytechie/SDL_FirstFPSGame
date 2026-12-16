#include "player.h"
#include "res_mgr.h"
#include "player_state_node.h"
#include "level_mgr.h"
#include "game_config.h"
#include "projectile_mgr.h"

#include <cmath>

Player::Player() {
    max_hp = 75;
    pos = Vector2(200, 100);

	hit_box->set_layer_src(CollisionLayer::None);
	hit_box->set_layer_dst(CollisionLayer::Enemy);

	hurt_box->set_layer_src(CollisionLayer::Player);
	hurt_box->set_layer_dst(CollisionLayer::None);

	hit_box->set_enabled(false);

    hurt_box->set_on_collide([&](const CollisionBox* box) {
        decrease_hp(box->get_damage());
        });

	timer_dash_cd.set_wait_time(CD_DASH);
	timer_dash_cd.set_on_timeout([&]() {
		is_dash_cd_comp = true;
		});

	timer_attack_cd.set_wait_time(CD_ATTACK);
	timer_attack_cd.set_one_shot(true);
	timer_attack_cd.set_on_timeout([&]() {
		is_attack_cd_comp = true;
        hit_box->set_enabled(false);
		});

	// 状态机  Attack  的时间不同放到不同角色类中添加
    state_machine.register_state(this, "Attack", new PlayerAttackState());
    state_machine.register_state(this, "Death", new PlayerDeathState());
    state_machine.register_state(this, "Idle", new PlayerIdleState());
    state_machine.register_state(this, "Jump", new PlayerJumpState());
    state_machine.register_state(this, "Run", new PlayerRunState());
    state_machine.register_state(this, "Dash", new PlayerDashState());

    state_machine.set_entry("Idle");
}

Player::~Player() {
    TTF_CloseFont(font);
}

void Player::init() {
    hp = max_hp;
    Character::attack = 1000 / hit_box->get_size().x;
    font = TTF_OpenFont("resources/IPix.ttf", 10);
    hit_box->set_damage(Character::attack);

    block_box->set_size(hurt_box->get_size());

    animation_pool["Attack"] = ResMgr::instance()->copy_animation(name + "_Attack");
    animation_pool["Death"] = ResMgr::instance()->copy_animation(name + "_Death");
    animation_pool["Idle"] = ResMgr::instance()->copy_animation(name + "_Idle");
    animation_pool["Jump"] = ResMgr::instance()->copy_animation(name + "_Jump");
    animation_pool["Run"] = ResMgr::instance()->copy_animation(name + "_Run");
}

void Player::set_current_animation(std::string state) {
    std::string file_name = name + "_" + state;
    current_animation = animation_pool[file_name];
    current_animation->reset();
    current_animation->set_loop(true);
}

void Player::clear_input() {
    is_left_key_down = false;
    is_right_key_down = false;
    is_jump_key_down = false;
    is_dash_key_down = false;
    is_attack_key_down = false;
    jump_buffer_timer = 0;
    attack_buffer_timer = 0;
}

void Player::reset() {
    clear_input();
    is_attack_cd_comp = true;
    is_attacking = false;
    is_dashing = false;
    is_invulnerable = false;
    is_jump_key_down = false;
    weapon = Weapon::Melee;
    combo_step = 0;
    combo_timer = 0;
    hit_flash_timer = 0;
    hit_box->set_damage(Character::attack);
    jump_count = 0;
    coyote_timer = 0;

    hp = max_hp;
    pos = Vector2(200, 0);
    velocity = Vector2(0, 0);
    state_machine.switch_state("Idle");
}

void Player::on_input(const SDL_Event& msg) {
    // 窗口失焦时清空按键状态，避免按键卡住
    if (msg.type == SDL_WINDOWEVENT) {
        if (msg.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
            msg.window.event == SDL_WINDOWEVENT_HIDDEN) {
            clear_input();
        }
        return;
    }

    if (hp <= 0) return;

    switch (msg.type) {
    case SDL_KEYDOWN:
        switch (msg.key.keysym.sym) {
        case SDLK_UP:
        case SDLK_w:
        case SDLK_SPACE:
            is_jump_key_down = true;
            if (!msg.key.repeat) {
                jump_buffer_timer = JUMP_BUFFER_TIME;
            }
            break;
        case SDLK_DOWN:
        case SDLK_s:
        case SDLK_LSHIFT:
            is_dash_key_down = true;
            break;
        case SDLK_LEFT:
        case SDLK_a:
            is_left_key_down = true;
            break;
        case SDLK_RIGHT:
        case SDLK_d:
            is_right_key_down = true;
            break;
        case SDLK_q:
            if (!msg.key.repeat) {
                toggle_weapon();
            }
            break;
        case SDLK_F1:
            if (DEBUG) {
                plus_max_hp(25);
                plus_attack(5);
                SDL_Log("plus max_hp and attack");
            }
            break;
        }
        break;

    case SDL_KEYUP:
        switch (msg.key.keysym.sym) {
        case SDLK_UP:
        case SDLK_w:
        case SDLK_SPACE:
            is_jump_key_down = false;
            // 松开跳跃键提前截断上升速度，实现跳跃高度可控
            if (!on_floor && velocity.y < -JUMP_CUT_MIN_SPEED) {
                velocity.y *= JUMP_CUT_FACTOR;
            }
            break;
        case SDLK_DOWN:
        case SDLK_s:
        case SDLK_LSHIFT:
            is_dash_key_down = false;
            break;
        case SDLK_LEFT:
        case SDLK_a:
            is_left_key_down = false;
            break;
        case SDLK_RIGHT:
        case SDLK_d:
            is_right_key_down = false;
            break;
        }
        break;

    case SDL_MOUSEBUTTONDOWN:
        if (msg.button.button == SDL_BUTTON_LEFT) {
            is_attack_key_down = true;
            attack_buffer_timer = ATTACK_BUFFER_TIME;
        }
        break;

    case SDL_MOUSEBUTTONUP:
        if (msg.button.button == SDL_BUTTON_LEFT) {
            is_attack_key_down = false;
        }
        break;
    }
}

void Player::on_update(float delta) {
    state_machine.on_update(delta);

    // 近战连段保持窗口
    if (combo_timer > 0) {
        combo_timer -= delta;
        if (combo_timer <= 0 && combo_step != 0) {
            combo_step = 0;
            hit_box->set_damage(Character::attack);
        }
    }

    // 远程武器射击
    if (hp > 0 && weapon == Weapon::Ranged && !is_dashing && can_fire_ranged()) {
        fire_ranged();
    }

    jump_buffer_timer -= delta;
    if (jump_buffer_timer < 0) jump_buffer_timer = 0;
    attack_buffer_timer -= delta;
    if (attack_buffer_timer < 0) attack_buffer_timer = 0;

    if (on_floor) {
        jump_count = 0;
        coyote_timer = COYOTE_TIME;
    }
    else {
        coyote_timer -= delta;
        if (coyote_timer < 0) coyote_timer = 0;
    }

    if (hp > 0 && !is_dashing) {
        float axis = (float)get_move_axis();
        float target = axis * SPEED_RUN;
        float rate;
        if (axis == 0) {
            rate = on_floor ? GROUND_DECEL : AIR_DECEL;
        }
        else if (velocity.x != 0 && (velocity.x > 0) != (axis > 0)) {
            // 反向输入时使用更大的转向减速度
            rate = on_floor ? GROUND_DECEL * 1.5f : AIR_DECEL * 1.5f;
        }
        else {
            rate = on_floor ? GROUND_ACCEL : AIR_ACCEL;
        }

        float diff = target - velocity.x;
        float max_step = rate * delta;
        if (std::fabs(diff) <= max_step) {
            velocity.x = target;
        }
        else {
            velocity.x += (diff > 0 ? 1.0f : -1.0f) * max_step;
        }
    }

    if (get_move_axis() != 0) {
        is_facing_right = (get_move_axis() > 0);
    }

    if (velocity.y > 5000) {
        hp = 0;
    }

    timer_dash_cd.on_update(delta);
    timer_attack_cd.on_update(delta);

    Character::on_update(delta);
}

void Player::on_render(Camera& camera) {
    Character::on_render(camera);

    // UI
    // 绘制血条  和攻击力
    SDL_Color color_rect = { 128,0,0,255 };
    SDL_Color color_hp = { 200,0,0,255 };

    Vector2 window_size = camera.get_window_size();
    // 叠加抖动偏移，保证 HUD 固定在屏幕上不随镜头震动
    Vector2 camera_pos = camera.get_pos() + camera.get_shake_offset();
    std::string tex_hp = u8"血量 : " + std::to_string(hp);
    text_hp.set(tex_hp.c_str(), font, Vector2(camera_pos.x + 20, camera_pos.y + window_size.y - 30), Text::TextType::Left, color_hp);
    SDL_Rect rect_max_hp = {
        camera_pos.x + 100,
        camera_pos.y + window_size.y - 35,
        max_hp,
        10
    };
    SDL_Rect rect_hp = {
        camera_pos.x + 100,
        camera_pos.y + window_size.y - 35,
        hp > 0 ? hp : 0,
        10
    };
    camera.draw_text(&text_hp);
    camera.draw_rect(&rect_max_hp, color_rect);
    camera.fill_rect(&rect_hp, color_hp);

    SDL_Color color_attack = { 0,0,128,255 };
    std::string tex_attack = u8"攻击力 : " + std::to_string(Character::attack);
    text_attack.set(tex_attack.c_str(), font, Vector2(camera_pos.x + 20, camera_pos.y + window_size.y - 15), Text::TextType::Left, color_attack);
    SDL_Rect rect_attack = {
        camera_pos.x + 100,
        camera_pos.y + window_size.y - 20,
        Character::attack * 3,
        10
    };
    camera.draw_text(&text_attack);
    camera.fill_rect(&rect_attack, color_attack);

    // 武器 / 连段提示
    SDL_Color color_weapon = { 20,20,20,255 };
    std::string tex_weapon = u8"武器(Q切换): ";
    if (weapon == Weapon::Ranged) {
        tex_weapon += u8"远程";
    }
    else {
        tex_weapon += u8"近战";
        if (combo_step > 0) {
            tex_weapon += u8" 连击 x" + std::to_string(combo_step + 1);
        }
    }
    text_weapon.set(tex_weapon.c_str(), font, Vector2(camera_pos.x + 20, camera_pos.y + 20), Text::TextType::Left, color_weapon);
    camera.draw_text(&text_weapon);
}

void Player::on_hurt() {
    // 受击音效与镜头反馈
    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("player_hurt"), 0);
    const GameConfig& cfg = GameConfig::instance();
    if (hp > 0) {
        LevelMgr::instance()->trigger_hit_feedback(cfg.player_shake, cfg.player_hitstop, cfg.player_shake_duration);
    }
    else {
        LevelMgr::instance()->trigger_hit_feedback(cfg.player_death_shake, cfg.player_death_hitstop, cfg.player_shake_duration);
    }
}

void Player::attack() {
    const GameConfig& cfg = GameConfig::instance();
    // 连段：在窗口内连续攻击推进 0→1→2，否则从第一段重新开始
    if (combo_timer > 0 && combo_step < 2) {
        combo_step++;
    }
    else if (combo_timer <= 0) {
        combo_step = 0;
    }
    else {
        combo_step = 0;
    }
    combo_timer = cfg.combo_window;

    float mult = 1.0f;
    if (combo_step == 1) mult = cfg.combo_damage_1;
    else if (combo_step == 2) mult = cfg.combo_damage_2;
    hit_box->set_damage((int)(Character::attack * mult));

    timer_attack_cd.set_wait_time(CD_ATTACK);
    timer_attack_cd.restart();
    is_attack_cd_comp = false;
    attack_buffer_timer = 0;
    hit_box->set_enabled(true);
}

void Player::fire_ranged() {
    const GameConfig& cfg = GameConfig::instance();
    timer_attack_cd.set_wait_time(cfg.projectile_cooldown);
    timer_attack_cd.restart();
    is_attack_cd_comp = false;
    attack_buffer_timer = 0;

    Vector2 spawn_pos = pos;
    spawn_pos.x += is_facing_right ? 30.0f : -30.0f;
    spawn_pos.y -= hurt_box->get_size().y * 0.55f;
    Vector2 vel(is_facing_right ? cfg.projectile_speed : -cfg.projectile_speed, 0.0f);
    int damage = (int)(Character::attack * cfg.projectile_damage_mult);
    if (damage < 1) damage = 1;
    ProjectileMgr::instance()->spawn_player_projectile(spawn_pos, vel, damage);
    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("player_attack_2"), 0);
}

void Player::toggle_weapon() {
    if (is_attacking || is_dashing) return;
    weapon = (weapon == Weapon::Melee) ? Weapon::Ranged : Weapon::Melee;
    attack_buffer_timer = 0;
    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("ui_switch"), 0);
}

void Player::jump() {
    jump_buffer_timer = 0;
    jump_count++;
    velocity.y = 0;
    velocity.y -= SPEED_JUMP;
    on_floor = false;
}

void Player::dash() {
    timer_dash_cd.restart();
    is_dash_cd_comp = false;
    velocity.x += is_facing_right ? SPEED_DASH : -SPEED_DASH;
}

void Player::hp_returning(int return_hp) {
    hp = hp + return_hp >= max_hp ? max_hp : hp + return_hp;

    if (DEBUG) {
        SDL_Log("player returning %d hp", return_hp);
    }
}

void Player::switch_state(const std::string& id) {
    state_machine.switch_state(id);
}