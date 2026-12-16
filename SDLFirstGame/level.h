#pragma once

#include <vector>
#include <fstream>
#include <algorithm>
#include "scene_mgr.h"
#include "enemy.h"
#include "item.h"
#include "game_config.h"

struct LevelBounds {
	float min_x = -10000.0f;
	float min_y = -2000.0f;
	float max_x = 20000.0f;
	float max_y = 2000.0f;
};

class Level {
public:
	Level() = default;

	virtual ~Level() {
		if (font) TTF_CloseFont(font);
		delete name;
        enemy_list.clear();
        item_list.clear();
	}
	Text* get_name() {
		return name;
	}
	std::vector<Enemy*> get_enemy_list() {
		return enemy_list;
	}
	std::vector<Item*> get_item_list() {
		return item_list;
	}

	void clear_object_lists() {
		enemy_list.clear();
		item_list.clear();
	}

	void remove_enemy_from_list(Enemy* enemy) {
		enemy_list.erase(std::remove(enemy_list.begin(), enemy_list.end(), enemy), enemy_list.end());
	}

	Vector2 get_spawn_point() const {
		return spawn_point;
	}

	void set_spawn_point(const Vector2& p) {
		spawn_point = p;
	}

	LevelBounds get_bounds() const {
		return bounds;
	}

	void set_bounds(const LevelBounds& b) {
		bounds = b;
		has_custom_bounds = true;
	}

    virtual void death_buff() {
        // 全图增益参数来自 config.json；Boss 不参与该增益
        const GameConfig& cfg = GameConfig::instance();
        int max_buff = cfg.get_death_buff_max(level_number);
        if (buff_count >= max_buff) return;
        buff_count++;
        int hp_buff = cfg.get_death_buff_hp(level_number);
        int atk_buff = cfg.get_death_buff_attack(level_number);
        if (DEBUG) {
            SDL_Log("Level%d death buff %d/%d: +%d attack, +%d hp", level_number, buff_count, max_buff, atk_buff, hp_buff);
        }
        for (Enemy* enemy : enemy_list) {
            if (enemy && !enemy->is_boss() && enemy->get_hp() > 0) {
                if (atk_buff != 0) enemy->plus_attack(atk_buff);
                if (hp_buff != 0) enemy->plus_max_hp(hp_buff);
            }
        }
    }

	virtual void load() {
        buff_count = 0;
        font = TTF_OpenFont("resources/IPix.ttf", 100);
        name = new Text(level_name, font, { 1280 / 2, 720 / 2 });

        std::ifstream f(level_config_path);
        if (!f.is_open()) {
            SDL_Log("Failed to open level config file: %s", level_config_path.c_str());
            return;
        }

        nlohmann::json data;
        try {
            data = nlohmann::json::parse(f);
        }
        catch (const nlohmann::json::parse_error& e) {
            SDL_Log("JSON parse error: %s", e.what());
            return;
        }

        for (auto& [enemy_name, enemy_group] : data["enemy"].items()) {
            for (int i = 0; i < enemy_group["pos_revive"].size(); i++) {
                nlohmann::json enemy_piece;

                enemy_piece["name"] = enemy_name;
                enemy_piece["pos_revive"] = enemy_group["pos_revive"][i];
                enemy_piece["hit_box_size"] = enemy_group["hit_box_size"];
                enemy_piece["hurt_box_size"] = enemy_group["hurt_box_size"];
                enemy_piece["max_hp"] = enemy_group["max_hp"];
                enemy_piece["animation_magnification"] = enemy_group["animation_magnification"][i];
                enemy_piece["animation_frame_delta"] = enemy_group["animation_frame_delta"];
                enemy_piece["attack"] = enemy_group["attack"];
                if (enemy_group.contains("enable_gravity")) {
                    enemy_piece["enable_gravity"] = enemy_group["enable_gravity"];
                }

                Enemy* enemy = new Enemy(enemy_piece);
                // 编辑模式下不设置重力
                //enemy->set_gravity_enabled(false);

                enemy_list.push_back(enemy);
            }
        }
        for (auto& [item_name, item_group] : data["item"].items()) {
            for (int i = 0; i < item_group["pos"].size(); i++) {
                nlohmann::json item_piece;

                item_piece["name"] = item_name;
                item_piece["pos"] = item_group["pos"][i];
                item_piece["is_block"] = item_group["is_block"];
                item_piece["block_box_size"] = item_group["block_box_size"];
                item_piece["animation_magnification"] = item_group["animation_magnification"][i];
                item_piece["animation_frame_delta"] = item_group["animation_frame_delta"];
                item_piece["relative_camera_speed"] = item_group["relative_camera_speed"];

                item_list.push_back(new Item(item_piece));
            }
        }

        // 关卡元数据：出生点与摄像机边界；旧关卡无 meta 时自动根据实心地形推算
        if (data.contains("meta") && data["meta"].is_object()) {
            const auto& meta = data["meta"];
            if (meta.contains("spawn") && meta["spawn"].is_array() && meta["spawn"].size() >= 2) {
                spawn_point = Vector2(meta["spawn"][0].get<float>(), meta["spawn"][1].get<float>());
            }
            if (meta.contains("bounds") && meta["bounds"].is_array() && meta["bounds"].size() >= 4) {
                bounds.min_x = meta["bounds"][0].get<float>();
                bounds.min_y = meta["bounds"][1].get<float>();
                bounds.max_x = meta["bounds"][2].get<float>();
                bounds.max_y = meta["bounds"][3].get<float>();
                has_custom_bounds = true;
            }
        }
        if (!has_custom_bounds) {
            compute_default_bounds();
        }
	}

	void compute_default_bounds() {
		bool found = false;
		float min_x = 0, min_y = 0, max_x = 0, max_y = 0;
		for (Item* item : item_list) {
			if (!item || !item->get_is_block()) continue;
			Vector2 size = item->get_block_box_size();
			if (size.x <= 0 || size.y <= 0) continue;
			Vector2 p = item->get_pos();
			float left = p.x - size.x / 2;
			float right = p.x + size.x / 2;
			float top = p.y - size.y;
			float bottom = p.y;
			if (!found) {
				min_x = left; max_x = right; min_y = top; max_y = bottom; found = true;
			}
			else {
				min_x = std::min(min_x, left);
				max_x = std::max(max_x, right);
				min_y = std::min(min_y, top);
				max_y = std::max(max_y, bottom);
			}
		}
		if (!found) return;
		bounds.min_x = min_x - 100.0f;
		bounds.max_x = max_x + 100.0f;
		bounds.min_y = min_y - 300.0f;
		bounds.max_y = max_y + 200.0f;
	}

protected:
    std::string level_name;
    std::string level_config_path;
    int level_number = 1;
    int buff_count = 0;
	TTF_Font* font = nullptr;
	Text* name = nullptr;
	std::vector<Enemy*> enemy_list;
	std::vector<Item*> item_list;
	Vector2 spawn_point{ 200.0f, 0.0f };
	LevelBounds bounds;
	bool has_custom_bounds = false;

};
