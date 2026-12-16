#pragma once
#include "level.h"

class Level4 : public Level {
public:
	void load() override {
		level_name = u8"终幕熔炉";
		level_config_path = "resources/level/level4.json";
		Level::load();
	}

	void death_buff() override {
		// 终关不再通过击杀给剩余敌人叠加全图增益，避免雪球式变强
		if (DEBUG) {
			SDL_Log("Final level: no global death buff");
		}
	}
};
