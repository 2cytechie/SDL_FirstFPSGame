#pragma once
#include "level.h"

class Level1 : public Level {
public:
    void load() override {
        level_name = u8"余烬沸血";
        level_config_path = "resources/level/level1.json";
        Level::load();
    }

    void death_buff() override {
        // 限次数的全图血量增益，避免后期击杀让剩余敌人无限变肉
        const int MAX_BUFF = 3;
        if (buff_count >= MAX_BUFF) return;
        buff_count++;
        if (DEBUG) {
            SDL_Log("Level1 death buff %d/%d: enemy plus HP", buff_count, MAX_BUFF);
        }
        for (Enemy* enemy : enemy_list) {
            if (enemy && enemy->get_hp() > 0) {
                enemy->plus_max_hp(2);
            }
        }
    }

private:
    int buff_count = 0;
};
