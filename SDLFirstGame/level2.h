#pragma once
#include "level.h"

class Level2 : public Level {
public:
    Level2() { level_number = 2; }

    void load() override {
        level_name = u8"余影渐拓";
        level_config_path = "resources/level/level2.json";
        Level::load();
    }
};
