#pragma once
#include "level.h"

class Level2 : public Level {
public:
    void load() override {
        level_name = u8"余影渐拓";
        level_config_path = "resources/level/level2.json";
        Level::load();
    }

    void death_buff() override {
        // 限次数的全图攻击增益，避免击杀数越多敌人攻击无限膨胀
        const int MAX_BUFF = 3;
        if (buff_count >= MAX_BUFF) return;
        buff_count++;
        if (DEBUG) {
            SDL_Log("Level2 death buff %d/%d: enemy plus attack/HP", buff_count, MAX_BUFF);
        }
        for (Enemy* enemy : enemy_list) {
            if (enemy && enemy->get_hp() > 0) {
                enemy->plus_attack(1);
                enemy->plus_max_hp(2);
            }
        }
    }

private:
    int buff_count = 0;
};
