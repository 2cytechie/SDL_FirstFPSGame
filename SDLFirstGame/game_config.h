#pragma once

#include <fstream>
#include <string>
#include <vector>
#include "json.hpp"

// 战斗表现、难度成长、掉落与 Boss 参数集中配置，可通过 resources/config.json 覆盖默认值
struct GameConfig {
	float enemy_hitstop = 0.035f;			// 命中敌人顿帧
	float enemy_death_hitstop = 0.06f;		// 击杀顿帧
	float player_hitstop = 0.05f;			// 玩家受击顿帧
	float player_death_hitstop = 0.08f;		// 玩家死亡顿帧

	float enemy_shake = 4.0f;				// 命中敌人震屏幅度
	float enemy_death_shake = 8.0f;			// 击杀震屏幅度
	float player_shake = 7.0f;				// 玩家受击震屏幅度
	float player_death_shake = 11.0f;		// 玩家死亡震屏幅度
	float enemy_shake_duration = 0.22f;		// 敌人受击震屏时长
	float player_shake_duration = 0.22f;	// 玩家受击震屏时长

	float hit_flash_time = 0.08f;			// 受击闪白时长

	float combo_window = 0.55f;				// 连段窗口
	float combo_time_scale = 0.85f;			// 后续连段动画时长倍率
	float combo_damage_1 = 1.15f;			// 第二段伤害倍率
	float combo_damage_2 = 1.5f;			// 第三段伤害倍率

	// 摄像机
	float camera_follow_speed = 12.0f;		// 摄像机跟随平滑速度
	float camera_lookahead = 160.0f;		// 朝向前瞻距离（像素）
	float camera_vertical_deadzone = 100.0f;	// 垂直死区半高（像素）

	// 音频（0~100）
	int music_volume = 100;					// 音乐音量
	int sfx_volume = 100;					// 音效音量

	// 帧率与等待策略
	bool vsync = false;						// 垂直同步开关（开启时由 SDL_RenderPresent 控制节奏）
	int target_fps = 144;					// 目标帧率（0 表示不限制，仅 vsync 关闭时生效）
	bool power_saving = false;				// 省电模式：目标帧率上限降为 60 FPS

	// 难度曲线（按关卡 1~4 索引）
	std::vector<float> level_enemy_hp_mult = { 1.0f, 1.25f, 1.6f, 2.0f };		// 敌人血量倍率
	std::vector<float> level_enemy_attack_mult = { 1.0f, 1.15f, 1.3f, 1.5f };	// 敌人攻击倍率
	std::vector<int> death_buff_max_count = { 3, 3, 2, 0 };					// 全图死亡增益最多次数
	std::vector<int> death_buff_hp = { 2, 2, 2, 0 };							// 每次增益增加的生命上限
	std::vector<int> death_buff_attack = { 0, 1, 1, 0 };						// 每次增益增加的攻击力

	// 玩家过关成长（按关卡 1~4 索引，相对角色基础值）
	std::vector<int> player_level_hp_bonus = { 25, 50, 80, 115 };
	std::vector<int> player_level_attack_bonus = { 5, 10, 16, 23 };

	// 击杀掉落回血
	float drop_heal_chance = 0.25f;			// 普通敌人掉落概率
	int drop_heal_amount = 12;				// 拾取回复生命
	float drop_heal_lifetime = 12.0f;		// 掉落存在时间（秒）
	int drop_heal_max_active = 4;			// 同屏最多同时存在的掉落数
	float drop_heal_pickup_radius = 70.0f;	// 拾取判定半径（像素）
	std::string drop_heal_asset = "flower_blue";	// 复用现有资源作为回血物外观
	float drop_heal_magnification = 2.5f;	// 掉落物显示放大倍率

	// 第 4 关多阶段 Boss
	bool boss_enabled = true;				// Boss 开关
	int boss_level = 4;						// Boss 所在关卡
	std::vector<float> boss_spawn = { 15900.0f, -646.0f };	// Boss 出生点（脚底）
	std::string boss_asset = "Minotaur";	// 复用现有敌人素材
	int boss_max_hp = 1800;					// Boss 最大生命
	int boss_attack = 30;					// Boss 基础攻击
	float boss_magnification = 2.4f;		// Boss 显示放大倍率
	float boss_animation_frame_delta = 0.15f;	// Boss 动画帧间隔
	std::vector<float> boss_hurt_box = { 150.0f, 210.0f };	// Boss 受击框
	std::vector<float> boss_hit_box = { 240.0f, 200.0f };	// Boss 攻击框
	float boss_walk_speed = 110.0f;			// 行走速度
	float boss_pursuit_speed = 210.0f;		// 追击速度
	float boss_attack_distance = 190.0f;	// 攻击距离
	float boss_pursuit_distance = 1600.0f;	// 主动追击距离
	float boss_max_pursuit_distance = 2400.0f;	// 最大离出生点追击距离
	float boss_attack_cd = 2.2f;			// 基础攻击冷却

	std::vector<float> boss_phase_thresholds = { 0.66f, 0.33f };	// 进入 2/3 阶段的生命比例阈值
	std::vector<float> boss_phase_attack_mult = { 1.0f, 1.3f, 1.65f };	// 各阶段攻击倍率
	std::vector<float> boss_phase_speed_mult = { 1.0f, 1.15f, 1.35f };	// 各阶段速度倍率
	std::vector<float> boss_phase_attack_cd = { 2.2f, 1.7f, 1.3f };		// 各阶段攻击冷却
	std::vector<std::vector<int>> boss_phase_tints = {
		{ 235, 200, 200 }, { 255, 150, 80 }, { 210, 95, 255 }
	};										// 各阶段调色（RGB 乘色）
	float boss_phase_shake = 14.0f;			// 阶段切换震屏幅度
	float boss_phase_hitstop = 0.08f;		// 阶段切换顿帧
	int boss_hp_bar_width = 620;			// 独立血条宽度
	int boss_hp_bar_height = 18;			// 独立血条高度
	int boss_hp_bar_top = 24;				// 独立血条距视口顶部偏移

	std::string boss_orb_asset = "Slime1";	// 环绕组合素材（复用现有怪物）
	float boss_orb_magnification = 2.2f;	// 环绕素材放大倍率
	int boss_orb_count = 2;					// 环绕素材数量
	float boss_orb_radius = 150.0f;			// 环绕半径
	float boss_orb_speed = 2.2f;			// 环绕角速度（弧度/秒）
	bool boss_drop_guaranteed = true;		// Boss 击杀必定掉落回血物

	static GameConfig& instance() {
		static GameConfig config;
		return config;
	}

	void load(const std::string& path) {
		std::ifstream f(path);
		if (!f.is_open()) return;

		try {
			nlohmann::json j;
			f >> j;
			auto set_float = [&](const char* key, float& value) {
				if (j.contains(key) && j[key].is_number()) {
					value = j[key].get<float>();
				}
			};
			auto set_int = [&](const char* key, int& value) {
				if (j.contains(key) && j[key].is_number_integer()) {
					value = j[key].get<int>();
				}
			};
			auto set_bool = [&](const char* key, bool& value) {
				if (!j.contains(key)) return;
				if (j[key].is_boolean()) {
					value = j[key].get<bool>();
				}
				else if (j[key].is_number_integer()) {
					value = j[key].get<int>() != 0;
				}
			};
			auto set_string = [&](const char* key, std::string& value) {
				if (j.contains(key) && j[key].is_string()) {
					value = j[key].get<std::string>();
				}
			};
			auto set_float_array = [&](const char* key, std::vector<float>& value) {
				if (!j.contains(key) || !j[key].is_array()) return;
				std::vector<float> parsed;
				for (const auto& item : j[key]) {
					if (!item.is_number()) return;
					parsed.push_back(item.get<float>());
				}
				if (!parsed.empty()) value = parsed;
			};
			auto set_int_array = [&](const char* key, std::vector<int>& value) {
				if (!j.contains(key) || !j[key].is_array()) return;
				std::vector<int> parsed;
				for (const auto& item : j[key]) {
					if (!item.is_number_integer()) return;
					parsed.push_back(item.get<int>());
				}
				if (!parsed.empty()) value = parsed;
			};
			auto set_tint_array = [&](const char* key, std::vector<std::vector<int>>& value) {
				if (!j.contains(key) || !j[key].is_array()) return;
				std::vector<std::vector<int>> parsed;
				for (const auto& color : j[key]) {
					if (!color.is_array() || color.size() < 3) return;
					std::vector<int> rgb;
					for (int i = 0; i < 3; i++) {
						if (!color[i].is_number_integer()) return;
						rgb.push_back(color[i].get<int>());
					}
					parsed.push_back(rgb);
				}
				if (!parsed.empty()) value = parsed;
			};

			set_float("enemy_hitstop", enemy_hitstop);
			set_float("enemy_death_hitstop", enemy_death_hitstop);
			set_float("player_hitstop", player_hitstop);
			set_float("player_death_hitstop", player_death_hitstop);
			set_float("enemy_shake", enemy_shake);
			set_float("enemy_death_shake", enemy_death_shake);
			set_float("player_shake", player_shake);
			set_float("player_death_shake", player_death_shake);
			set_float("enemy_shake_duration", enemy_shake_duration);
			set_float("player_shake_duration", player_shake_duration);
			set_float("hit_flash_time", hit_flash_time);
			set_float("combo_window", combo_window);
			set_float("combo_time_scale", combo_time_scale);
			set_float("combo_damage_1", combo_damage_1);
			set_float("combo_damage_2", combo_damage_2);
			set_float("camera_follow_speed", camera_follow_speed);
			set_float("camera_lookahead", camera_lookahead);
			set_float("camera_vertical_deadzone", camera_vertical_deadzone);
			set_int("music_volume", music_volume);
			set_int("sfx_volume", sfx_volume);
			set_bool("vsync", vsync);
			set_int("target_fps", target_fps);
			set_bool("power_saving", power_saving);

			set_float_array("level_enemy_hp_mult", level_enemy_hp_mult);
			set_float_array("level_enemy_attack_mult", level_enemy_attack_mult);
			set_int_array("death_buff_max_count", death_buff_max_count);
			set_int_array("death_buff_hp", death_buff_hp);
			set_int_array("death_buff_attack", death_buff_attack);
			set_int_array("player_level_hp_bonus", player_level_hp_bonus);
			set_int_array("player_level_attack_bonus", player_level_attack_bonus);

			set_float("drop_heal_chance", drop_heal_chance);
			set_int("drop_heal_amount", drop_heal_amount);
			set_float("drop_heal_lifetime", drop_heal_lifetime);
			set_int("drop_heal_max_active", drop_heal_max_active);
			set_float("drop_heal_pickup_radius", drop_heal_pickup_radius);
			set_string("drop_heal_asset", drop_heal_asset);
			set_float("drop_heal_magnification", drop_heal_magnification);

			set_bool("boss_enabled", boss_enabled);
			set_int("boss_level", boss_level);
			set_float_array("boss_spawn", boss_spawn);
			set_string("boss_asset", boss_asset);
			set_int("boss_max_hp", boss_max_hp);
			set_int("boss_attack", boss_attack);
			set_float("boss_magnification", boss_magnification);
			set_float("boss_animation_frame_delta", boss_animation_frame_delta);
			set_float_array("boss_hurt_box", boss_hurt_box);
			set_float_array("boss_hit_box", boss_hit_box);
			set_float("boss_walk_speed", boss_walk_speed);
			set_float("boss_pursuit_speed", boss_pursuit_speed);
			set_float("boss_attack_distance", boss_attack_distance);
			set_float("boss_pursuit_distance", boss_pursuit_distance);
			set_float("boss_max_pursuit_distance", boss_max_pursuit_distance);
			set_float("boss_attack_cd", boss_attack_cd);
			set_float_array("boss_phase_thresholds", boss_phase_thresholds);
			set_float_array("boss_phase_attack_mult", boss_phase_attack_mult);
			set_float_array("boss_phase_speed_mult", boss_phase_speed_mult);
			set_float_array("boss_phase_attack_cd", boss_phase_attack_cd);
			set_tint_array("boss_phase_tints", boss_phase_tints);
			set_float("boss_phase_shake", boss_phase_shake);
			set_float("boss_phase_hitstop", boss_phase_hitstop);
			set_int("boss_hp_bar_width", boss_hp_bar_width);
			set_int("boss_hp_bar_height", boss_hp_bar_height);
			set_int("boss_hp_bar_top", boss_hp_bar_top);
			set_string("boss_orb_asset", boss_orb_asset);
			set_float("boss_orb_magnification", boss_orb_magnification);
			set_int("boss_orb_count", boss_orb_count);
			set_float("boss_orb_radius", boss_orb_radius);
			set_float("boss_orb_speed", boss_orb_speed);
			set_bool("boss_drop_guaranteed", boss_drop_guaranteed);
		}
		catch (...) {
			// 配置错误时保留默认值
		}
	}

	// 安全按关卡取值（level_number 从 1 开始）
	static int level_index(int level_number, size_t size) {
		int idx = level_number - 1;
		if (idx < 0 || idx >= (int)size) return -1;
		return idx;
	}

	float get_level_enemy_hp_mult(int level_number) const {
		int idx = level_index(level_number, level_enemy_hp_mult.size());
		if (idx < 0) return 1.0f;
		return level_enemy_hp_mult[idx] > 0 ? level_enemy_hp_mult[idx] : 1.0f;
	}
	float get_level_enemy_attack_mult(int level_number) const {
		int idx = level_index(level_number, level_enemy_attack_mult.size());
		if (idx < 0) return 1.0f;
		return level_enemy_attack_mult[idx] > 0 ? level_enemy_attack_mult[idx] : 1.0f;
	}
	int get_death_buff_max(int level_number) const {
		int idx = level_index(level_number, death_buff_max_count.size());
		return idx < 0 ? 0 : death_buff_max_count[idx];
	}
	int get_death_buff_hp(int level_number) const {
		int idx = level_index(level_number, death_buff_hp.size());
		return idx < 0 ? 0 : death_buff_hp[idx];
	}
	int get_death_buff_attack(int level_number) const {
		int idx = level_index(level_number, death_buff_attack.size());
		return idx < 0 ? 0 : death_buff_attack[idx];
	}
	int get_player_hp_bonus(int level_number) const {
		int idx = level_index(level_number, player_level_hp_bonus.size());
		return idx < 0 ? 0 : player_level_hp_bonus[idx];
	}
	int get_player_attack_bonus(int level_number) const {
		int idx = level_index(level_number, player_level_attack_bonus.size());
		return idx < 0 ? 0 : player_level_attack_bonus[idx];
	}
};
