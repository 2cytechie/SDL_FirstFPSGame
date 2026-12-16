#include "enemy_state_node.h"
#include "level_mgr.h"
#include "scene_mgr.h"
#include "util.h"

void EnemyAttackState::on_enter(Enemy* enemy) {
    enemy->set_animation("Attack");

    attack_timer.set_wait_time(range_randomF(1.0f, 1.5f));
    attack_timer.set_one_shot(true);
    attack_timer.set_on_timeout([enemy]()
        {
            enemy->get_hit_box()->set_enabled(true);
        });

    timer.set_wait_time(enemy->get_current_animation_time());
    timer.set_one_shot(true);
    timer.set_on_timeout([enemy]()
        {
            enemy->set_attacking(false);
        });

    enemy->set_attacking(true);
    update_hit_box_pos(enemy);
    enemy->attack();
    attack_timer.restart();
    timer.restart();

    //switch (range_random(1, 3))
    //{
    //case 1:
    //    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("player_attack_1"), 0);
    //    break;
    //case 2:
    //    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("player_attack_2"), 0);
    //    break;
    //case 3:
    //    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("player_attack_3"), 0);
    //    break;
    //}
}

void EnemyAttackState::on_update(Enemy* enemy, float delta) {
    timer.on_update(delta);
    update_hit_box_pos(enemy);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("Death");
    else if (!enemy->get_attacking())
    {
        Player* player = LevelMgr::instance()->get_player();
        if (!player) {
            enemy->switch_state("Idle");
            return;
        }
        Vector2 player_pos = player->get_pos();
        if (enemy->can_pursuit(player_pos)) {
            enemy->switch_state("Pursuit");
        }
        else {
            enemy->switch_state("Return");
        }
    }
}

void EnemyAttackState::on_exit(Enemy* enemy) {
    enemy->get_hit_box()->set_enabled(false);
}

void EnemyAttackState::update_hit_box_pos(Enemy* enemy) {
    CollisionBox* hit_box = enemy->get_hit_box();
    Vector2 size_hit_box = hit_box->get_size();
    Vector2 player_pos = enemy->get_pos();
    Vector2 pos_hit_box = player_pos;
    pos_hit_box.y -= size_hit_box.y / 2;
    pos_hit_box.x += (enemy->facing_right() ? size_hit_box.x : -size_hit_box.x) / 2;
    hit_box->set_pos(pos_hit_box);
}

void EnemyDeathState::on_enter(Enemy* enemy)
{
    enemy->set_animation("Death");
    timer.set_wait_time(enemy->get_current_animation_time());
    timer.set_one_shot(true);
    timer.set_on_timeout([enemy]()
        {
            // 杀死敌人固定回复5点生命
            if (LevelMgr::instance()->get_player()) {
                LevelMgr::instance()->get_player()->hp_returning(5);
            }

            if (DEBUG) {
                SDL_Log("Enemy: %s Death !!!",enemy->get_name().c_str());
            }

            LevelMgr::instance()->queue_enemy_death(enemy);
        });
    timer.restart();
}

void EnemyDeathState::on_update(Enemy* enemy, float delta) {
    timer.on_update(delta);
}

void EnemyIdleState::on_enter(Enemy* enemy)
{
    enemy->set_animation("Idle");

    timer.set_wait_time(range_randomF(2.0f,4.0f));
    timer.set_one_shot(true);
    timer.set_on_timeout([enemy]() {
        if (SceneMgr::instance()->get_scene_type() != SceneMgr::SceneType::Edit &&
            enemy->is_gravity_enabled()) {
            enemy->switch_state("Walk");
        }
        });
    timer.restart();

    enemy->idle();
}

void EnemyIdleState::on_update(Enemy* enemy, float delta)
{
    timer.on_update(delta);
    Player* player = LevelMgr::instance()->get_player();
    if (!player) return;
    Vector2 player_pos = player->get_pos();

    if (SceneMgr::instance()->get_scene_type() != SceneMgr::SceneType::Edit) {
        if (enemy->get_hp() <= 0)
            enemy->switch_state("Death");
        else if (enemy->can_attack(player_pos))
            enemy->switch_state("Attack");
        else if (enemy->can_pursuit(player_pos))
            enemy->switch_state("Pursuit");
    }
}

void EnemyTakeHitState::on_enter(Enemy* enemy) {
    enemy->set_animation("TakeHit");

    timer.set_wait_time(enemy->get_current_animation_time());
    timer.set_one_shot(true);
    timer.set_on_timeout([enemy]()
        {
            enemy->switch_state("Idle");
        });
    timer.restart();
    if (DEBUG) {
        SDL_Log("Enemy: %s TakeHit", enemy->get_name().c_str());
    }

    Mix_PlayChannel(-1, ResMgr::instance()->find_audio("enemy_takehit"), 0);
}

void EnemyTakeHitState::on_update(Enemy* enemy, float delta) {
    timer.on_update(delta);
    if (enemy->get_hp() <= 0) {
        enemy->switch_state("Death");
    }
}

void EnemyWalkState::on_enter(Enemy* enemy)
{
    enemy->set_animation("Run");

    timer.set_wait_time(range_randomF(0.5f,1.0f));
    timer.set_one_shot(true);
    timer.set_on_timeout([enemy]() {
        enemy->switch_state("Idle");
        });
    timer.restart();

    enemy->walk();
}

void EnemyWalkState::on_update(Enemy* enemy, float delta)
{
    timer.on_update(delta);
    Player* player = LevelMgr::instance()->get_player();
    if (!player) return;
    Vector2 player_pos = player->get_pos();

    if (enemy->get_hp() <= 0)
        enemy->switch_state("Death");
    else if (enemy->can_attack(player_pos))
        enemy->switch_state("Attack");
    else if(enemy->can_pursuit(player_pos))
        enemy->switch_state("Pursuit");
}

void EnemyWalkState::on_exit(Enemy* enemy) {

}

void EnemyPursuitState::on_enter(Enemy* enemy)
{
    enemy->set_animation("Run");

}

void EnemyPursuitState::on_update(Enemy* enemy, float delta)
{
    Player* player = LevelMgr::instance()->get_player();
    if (!player) return;
    Vector2 player_pos = player->get_pos();
    enemy->pursuit(player_pos);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("Death");
    else if (enemy->can_attack(player_pos))
        enemy->switch_state("Attack");
    else if (enemy->need_return(player_pos))
        enemy->switch_state("Return");
}

void EnemyPursuitState::on_exit(Enemy* enemy) {
    
}

void EnemyReturnState::on_enter(Enemy* enemy)
{
    enemy->set_animation("Run");

}

void EnemyReturnState::on_update(Enemy* enemy, float delta)
{
    Player* player = LevelMgr::instance()->get_player();
    if (!player) return;
    Vector2 player_pos = player->get_pos();

    enemy->return_revive();
    if (enemy->get_hp() <= 0)
        enemy->switch_state("Death");
    else if (enemy->can_pursuit(player_pos))
        enemy->switch_state("Pursuit");
    else if (enemy->finish_retrun())
        enemy->switch_state("Idle");

}

void EnemyReturnState::on_exit(Enemy* enemy){

}