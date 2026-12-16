#pragma once
#include "level.h"

class Level1 : public Level {
public:
    Level1() { level_number = 1; }

    void load() override {
        level_name = u8"余烬沸血";
        level_config_path = "resources/level/level1.json";
        Level::load();
    }
};
