#pragma once
#include "level.h"

class Level4 : public Level {
public:
	Level4() { level_number = 4; }

	void load() override {
		level_name = u8"终幕熔炉";
		level_config_path = "resources/level/level4.json";
		Level::load();
	}
};
