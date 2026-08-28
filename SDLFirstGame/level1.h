#pragma once
#include "level.h"

class Level1 : public Level {
    void load() override {
        level_name = u8"余烬沸血";
        level_config_path = "resources\\level\\level1.json";

        Level::load();
    }


	void death_buff() override {
		// 增加血量
		if (DEBUG) {
			SDL_Log("Enemy plus HP");
		}
		for (Enemy* enemy : enemy_list) {
			enemy->plus_max_hp(5);
		}
	}
};
