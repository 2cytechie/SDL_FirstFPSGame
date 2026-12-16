#pragma once
#include "level.h"

class Level3 : public Level {
public:
	Level3() { buff_count = 0; }

	void load() override {
		level_name = u8"残响回廊";
		level_config_path = "resources/level/level3.json";
		Level::load();
	}

	void death_buff() override {
		const int MAX_BUFF = 2;
		if (buff_count >= MAX_BUFF) return;
		buff_count++;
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
