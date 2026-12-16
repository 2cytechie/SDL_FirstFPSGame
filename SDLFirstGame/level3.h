#pragma once
#include "level.h"

class Level3 : public Level {
public:
	Level3() { level_number = 3; }

	void load() override {
		level_name = u8"残响回廊";
		level_config_path = "resources/level/level3.json";
		Level::load();
	}
};
