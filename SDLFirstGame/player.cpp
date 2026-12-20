#include "player.h"
#include "res_mgr.h"
#include "player_state_node.h"
#include "level_mgr.h"
#include "game_config.h"
#include "game_rules.h"
#include "character_name.h"
#include "input_mgr.h"
#include "scene_mgr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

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
    if (font) TTF_CloseFont(font);
    if (hud_font) TTF_CloseFont(hud_font);
    font = nullptr;
    hud_font = nullptr;
}

void Player::init() {
    const GameConfig& cfg = GameConfig::instance();
    auto it = std::find(PlayerName.begin(), PlayerName.end(), name);
    character_index = (it == PlayerName.end()) ? 0 : (int)(it - PlayerName.begin());

    base_max_hp = cfg.get_char_base_hp(character_index);
    base_attack = cfg.get_char_base_attack(character_index);
    move_speed = cfg.get_char_move_speed(character_index);
    growth_hp_mult = cfg.get_char_growth_hp_mult(character_index);
    growth_attack_mult = cfg.get_char_growth_attack_mult(character_index);
    skill_cd_total = cfg.get_char_skill_cd(character_index);
    max_hp = base_max_hp;
    hp = max_hp;
    Character::attack = base_attack;
    base_hit_box_size = hit_box->get_size();
    font = TTF_OpenFont("resources/IPix.ttf", 10);
    hud_font = TTF_OpenFont("resources/IPix.ttf", 14);
    hit_box->set_damage(get_effective_attack());

    block_box->set_size(hurt_box->get_size());

    animation_pool["Attack"] = ResMgr::instance()->copy_animation(name + "_Attack");
    animation_pool["Death"] = ResMgr::instance()->copy_animation(name + "_Death");
    animation_pool["Idle"] = ResMgr::instance()->copy_animation(name + "_Idle");
    animation_pool["Jump"] = ResMgr::instance()->copy_animation(name + "_Jump");
    animation_pool["Run"] = ResMgr::instance()->copy_animation(name + "_Run");
}

int Player::get_effective_attack() const {
    int atk = Character::attack;
    if (atk_buff_timer > 0.0f && atk_buff_mult > 0.0f) {
        atk = (int)std::lround(atk * (1.0f + atk_buff_mult));
    }
    return atk < 1 ? 1 : atk;
}

void Player::show_toast(const std::string& msg) {
    toast_text = msg;
    toast_timer = GameConfig::instance().pickup_toast_duration;
}

bool Player::activate_skill() {
    if (!can_activate_skill()) return false;
    const GameConfig& cfg = GameConfig::instance();
    float duration = cfg.get_char_skill_duration(character_index);
    float dmg_mult = cfg.get_char_skill_damage_mult(character_index);
    float reach = cfg.get_char_skill_reach_mult(character_index);
    float bonus = cfg.get_char_skill_bonus(character_index);
    float impulse = cfg.get_char_skill_impulse(character_index);

    skill_cd_timer = skill_cd_total;
    ResMgr::instance()->play_sfx("player_attack_2");

    if (dmg_mult > 0.0f) {
        // 攻击型技能：临时扩展攻击框与伤害，持续 duration 后恢复
        end_skill_hit();
        skill_centered = (character_index == 3);
        Vector2 size = base_hit_box_size * (reach > 0.05f ? reach : 1.0f);
        hit_box->set_size(size);
        hit_box->set_damage((int)std::lround(get_effective_attack() * dmg_mult));
        hit_box->set_enabled(true);
        skill_hit_active = true;
        skill_hit_timer = duration;
        update_skill_hit_box();
    }

    if (impulse > 0.0f) {
        skill_impulse_timer = duration;
        skill_impulse_speed = impulse;
        skill_impulse_dir = is_facing_right ? 1 : -1;
    }

    if (character_index == 2 && bonus > 0.0f) {
        // 战吼：攻击提升 + 减伤
        atk_buff_mult = std::max(atk_buff_mult, bonus);
        atk_buff_timer = std::max(atk_buff_timer, duration);
        guard_reduction = std::max(guard_reduction, bonus);
        guard_timer = std::max(guard_timer, duration);
    }
    else if (character_index == 5 && bonus > 0.0f) {
        // 金钟罩：高额减伤
        guard_reduction = std::max(guard_reduction, bonus);
        guard_timer = std::max(guard_timer, duration);
    }

    if (DEBUG) {
        SDL_Log("Player skill activated: %s", cfg.get_char_skill_name(character_index).c_str());
    }
    return true;
}

void Player::apply_pickup(int type) {
    const GameConfig& cfg = GameConfig::instance();
    char buf[128];
    if (type == 0) {
        atk_buff_mult = std::max(atk_buff_mult, cfg.pickup_attack_mult);
        atk_buff_timer = std::max(atk_buff_timer, cfg.pickup_attack_duration);
        std::snprintf(buf, sizeof(buf), u8"获得 %s：攻击 +%d%%（%.0f秒）",
            cfg.get_pickup_name(type).c_str(), (int)std::lround(cfg.pickup_attack_mult * 100),
            cfg.pickup_attack_duration);
    }
    else if (type == 1) {
        speed_buff_mult = std::max(speed_buff_mult, cfg.pickup_speed_mult);
        speed_buff_timer = std::max(speed_buff_timer, cfg.pickup_speed_duration);
        std::snprintf(buf, sizeof(buf), u8"获得 %s：移速 +%d%%（%.0f秒）",
            cfg.get_pickup_name(type).c_str(), (int)std::lround(cfg.pickup_speed_mult * 100),
            cfg.pickup_speed_duration);
    }
    else {
        guard_reduction = std::max(guard_reduction, cfg.pickup_guard_reduction);
        guard_timer = std::max(guard_timer, cfg.pickup_guard_duration);
        std::snprintf(buf, sizeof(buf), u8"获得 %s：受伤 -%d%%（%.0f秒）",
            cfg.get_pickup_name(type).c_str(), (int)std::lround(cfg.pickup_guard_reduction * 100),
            cfg.pickup_guard_duration);
    }
    show_toast(buf);
}

void Player::update_skill_hit_box() {
    if (!skill_hit_active) return;
    Vector2 size = hit_box->get_size();
    Vector2 box_pos = pos;
    box_pos.y -= size.y / 2.0f;
    if (skill_centered) {
        box_pos.x = pos.x;
    }
    else {
        box_pos.x += (is_facing_right ? size.x : -size.x) / 2.0f;
    }
    hit_box->set_pos(box_pos);
}

void Player::end_skill_hit() {
    if (!skill_hit_active) return;
    skill_hit_active = false;
    skill_centered = false;
    skill_hit_timer = 0.0f;
    hit_box->set_size(base_hit_box_size);
    hit_box->set_damage(get_effective_attack());
    hit_box->set_enabled(false);
}

void Player::decrease_hp(int damage) {
    if (damage > 0 && guard_timer > 0.0f && guard_reduction > 0.0f) {
        float reduction = std::min(0.9f, guard_reduction);
        damage = (int)std::lround(damage * (1.0f - reduction));
        if (damage < 1) damage = 1;
    }
    int before = hp;
    Character::decrease_hp(damage);
    int lost = before - hp;
    if (lost > 0) {
        LevelMgr::instance()->record_player_damage(lost);
    }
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

void Player::apply_level_growth(int level_number) {
    const GameConfig& cfg = GameConfig::instance();
    max_hp = base_max_hp + scaled_growth(cfg.get_player_hp_bonus(level_number), growth_hp_mult);
    Character::attack = base_attack + scaled_growth(cfg.get_player_attack_bonus(level_number), growth_attack_mult);
    hp = max_hp;
    hit_box->set_damage(get_effective_attack());
}

void Player::reset() {
    clear_input();
    end_skill_hit();
    is_attack_cd_comp = true;
    is_attacking = false;
    is_dashing = false;
    is_invulnerable = false;
    is_jump_key_down = false;
    jump_was_held = false;
    combo_step = 0;
    combo_timer = 0;
    hit_flash_timer = 0;
    jump_count = 0;
    coyote_timer = 0;
    atk_buff_mult = 0.0f;
    atk_buff_timer = 0.0f;
    speed_buff_mult = 0.0f;
    speed_buff_timer = 0.0f;
    guard_reduction = 0.0f;
    guard_timer = 0.0f;
    skill_cd_timer = 0.0f;
    skill_impulse_timer = 0.0f;
    skill_impulse_speed = 0.0f;
    toast_timer = 0.0f;
    toast_text.clear();
    hit_box->set_size(base_hit_box_size);
    hit_box->set_damage(get_effective_attack());
    hit_box->set_enabled(false);

    hp = max_hp;
    pos = Vector2(200, 0);
    velocity = Vector2(0, 0);
    state_machine.switch_state("Idle");
}

void Player::on_input(const SDL_Event& msg) {
    // 输入统一由 InputManager 轮询；仅保留失焦清理
    if (msg.type == SDL_WINDOWEVENT) {
        if (msg.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
            msg.window.event == SDL_WINDOWEVENT_HIDDEN) {
            clear_input();
        }
    }
}

void Player::on_update(float delta) {
    InputManager* input = InputManager::instance();
    bool gameplay_input = SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::GameOn;
    if (gameplay_input) {
        if (input->just(InputManager::Action::Jump)) {
            jump_buffer_timer = JUMP_BUFFER_TIME;
        }
        if (input->just(InputManager::Action::Attack)) {
            attack_buffer_timer = ATTACK_BUFFER_TIME;
        }
        if (hp > 0 && input->just(InputManager::Action::Skill)) {
            activate_skill();
        }
        if (DEBUG && input->is_key_just(SDLK_F1)) {
            plus_max_hp(25);
            plus_attack(5);
            SDL_Log("plus max_hp and attack");
        }
        is_left_key_down = input->held(InputManager::Action::Left);
        is_right_key_down = input->held(InputManager::Action::Right);
        is_dash_key_down = input->held(InputManager::Action::Dash);
        is_attack_key_down = input->held(InputManager::Action::Attack);

        bool jump_held = input->held(InputManager::Action::Jump);
        is_jump_key_down = jump_held;
        if (jump_was_held && !jump_held) {
            // 松开跳跃键提前截断上升速度，实现跳跃高度可控
            if (!on_floor && velocity.y < -JUMP_CUT_MIN_SPEED) {
                velocity.y *= JUMP_CUT_FACTOR;
            }
        }
        jump_was_held = jump_held;
    }

    state_machine.on_update(delta);

    // 增益与技能计时
    if (skill_cd_timer > 0.0f) {
        skill_cd_timer -= delta;
        if (skill_cd_timer < 0.0f) skill_cd_timer = 0.0f;
    }
    if (toast_timer > 0.0f) {
        toast_timer -= delta;
        if (toast_timer < 0.0f) toast_timer = 0.0f;
    }
    if (atk_buff_timer > 0.0f) {
        atk_buff_timer -= delta;
        if (atk_buff_timer <= 0.0f) {
            atk_buff_timer = 0.0f;
            atk_buff_mult = 0.0f;
            if (!skill_hit_active) hit_box->set_damage(get_effective_attack());
        }
    }
    if (speed_buff_timer > 0.0f) {
        speed_buff_timer -= delta;
        if (speed_buff_timer <= 0.0f) {
            speed_buff_timer = 0.0f;
            speed_buff_mult = 0.0f;
        }
    }
    if (guard_timer > 0.0f) {
        guard_timer -= delta;
        if (guard_timer <= 0.0f) {
            guard_timer = 0.0f;
            guard_reduction = 0.0f;
        }
    }
    if (skill_hit_active) {
        skill_hit_timer -= delta;
        if (skill_hit_timer <= 0.0f) {
            end_skill_hit();
        }
    }
    if (skill_impulse_timer > 0.0f) {
        skill_impulse_timer -= delta;
        if (skill_impulse_timer < 0.0f) skill_impulse_timer = 0.0f;
    }

    // 近战连段保持窗口（完整攻击动画播放期间不消耗，避免连段在动画结束前过期）
    if (!is_attacking && combo_timer > 0) {
        combo_timer -= delta;
        if (combo_timer <= 0 && combo_step != 0) {
            combo_step = 0;
            if (!skill_hit_active) hit_box->set_damage(get_effective_attack());
        }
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
        if (skill_impulse_timer > 0.0f) {
            velocity.x = skill_impulse_dir * skill_impulse_speed;
        }
        else {
            float axis = (float)get_move_axis();
            float speed = move_speed * (1.0f + (speed_buff_timer > 0.0f ? speed_buff_mult : 0.0f));
            float target = axis * speed;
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
    }

    if (get_move_axis() != 0 && skill_impulse_timer <= 0.0f) {
        is_facing_right = (get_move_axis() > 0);
    }

    if (velocity.y > 5000) {
        hp = 0;
    }

    timer_dash_cd.on_update(delta);
    timer_attack_cd.on_update(delta);

    Character::on_update(delta);

    if (skill_hit_active) {
        update_skill_hit_box();
    }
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
    int eff_attack = get_effective_attack();
    std::string tex_hp = u8"血量 : " + std::to_string(hp);
    text_hp.set(tex_hp.c_str(), font, Vector2(camera_pos.x + 20, camera_pos.y + window_size.y - 54), Text::TextType::Left, color_hp);
    SDL_Rect rect_max_hp = {
        (int)(camera_pos.x + 100),
        (int)(camera_pos.y + window_size.y - 59),
        max_hp,
        10
    };
    SDL_Rect rect_hp = {
        (int)(camera_pos.x + 100),
        (int)(camera_pos.y + window_size.y - 59),
        hp > 0 ? hp : 0,
        10
    };
    camera.draw_text(&text_hp);
    camera.draw_rect(&rect_max_hp, color_rect);
    camera.fill_rect(&rect_hp, color_hp);

    SDL_Color color_attack = { 0,0,128,255 };
    std::string tex_attack = u8"攻击力 : " + std::to_string(eff_attack);
    if (atk_buff_timer > 0.0f && atk_buff_mult > 0.0f) {
        tex_attack += u8" (+" + std::to_string((int)std::lround(atk_buff_mult * 100)) + "%)";
    }
    text_attack.set(tex_attack.c_str(), font, Vector2(camera_pos.x + 20, camera_pos.y + window_size.y - 38), Text::TextType::Left, color_attack);
    SDL_Rect rect_attack = {
        (int)(camera_pos.x + 100),
        (int)(camera_pos.y + window_size.y - 43),
        eff_attack * 3,
        10
    };
    camera.draw_text(&text_attack);
    camera.fill_rect(&rect_attack, color_attack);

    // 技能冷却提示
    if (hud_font) {
        const GameConfig& cfg = GameConfig::instance();
        std::string skill_key = InputManager::instance()->binding_display(InputManager::Action::Skill);
        std::string skill_name = cfg.get_char_skill_name(character_index);
        char skill_buf[192];
        if (skill_cd_timer <= 0.0f) {
            std::snprintf(skill_buf, sizeof(skill_buf), u8"技能[%s] %s : 就绪", skill_key.c_str(), skill_name.c_str());
        }
        else {
            std::snprintf(skill_buf, sizeof(skill_buf), u8"技能[%s] %s : 冷却 %.1fs", skill_key.c_str(), skill_name.c_str(), skill_cd_timer);
        }
        text_skill.set(skill_buf, font, Vector2(camera_pos.x + 20, camera_pos.y + window_size.y - 20), Text::TextType::Left, SDL_Color{ 30, 90, 160, 255 });
        camera.draw_text(&text_skill);

        // 当前增益（右下角）
        std::string buff_line;
        if (atk_buff_timer > 0.0f) {
            char b[64]; std::snprintf(b, sizeof(b), u8"攻击+%d%% %.1fs", (int)std::lround(atk_buff_mult * 100), atk_buff_timer);
            if (!buff_line.empty()) buff_line += "  |  ";
            buff_line += b;
        }
        if (speed_buff_timer > 0.0f) {
            char b[64]; std::snprintf(b, sizeof(b), u8"移速+%d%% %.1fs", (int)std::lround(speed_buff_mult * 100), speed_buff_timer);
            if (!buff_line.empty()) buff_line += "  |  ";
            buff_line += b;
        }
        if (guard_timer > 0.0f) {
            char b[64]; std::snprintf(b, sizeof(b), u8"减伤%d%% %.1fs", (int)std::lround(guard_reduction * 100), guard_timer);
            if (!buff_line.empty()) buff_line += "  |  ";
            buff_line += b;
        }
        if (!buff_line.empty()) {
            std::string full = u8"增益: " + buff_line;
            text_buffs.set(full.c_str(), font, Vector2(0, 0), Text::TextType::Right, SDL_Color{ 120, 60, 20, 255 });
            text_buffs.position = Vector2(camera_pos.x + window_size.x - 20, camera_pos.y + window_size.y - 12);
            camera.draw_text(&text_buffs);
        }

        if (toast_timer > 0.0f && !toast_text.empty()) {
            text_toast.set(toast_text.c_str(), hud_font,
                Vector2(camera_pos.x + window_size.x / 2, camera_pos.y + window_size.y - 96),
                Text::TextType::Center, SDL_Color{ 255, 240, 160, 255 });
            camera.draw_text(&text_toast);
        }
    }
}

void Player::on_hurt() {
    // 受击音效与镜头反馈
    ResMgr::instance()->play_sfx("player_hurt");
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
    hit_box->set_damage((int)(get_effective_attack() * mult));

    timer_attack_cd.set_wait_time(CD_ATTACK);
    timer_attack_cd.restart();
    is_attack_cd_comp = false;
    attack_buffer_timer = 0;
    hit_box->set_enabled(true);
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
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
