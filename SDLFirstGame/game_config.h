#pragma once

#include <algorithm>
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

	// 窗口与显示设置（设置页可调并写回 config.json）
	int window_width = 1280;
	int window_height = 720;
	bool fullscreen = false;
	int volume_step = 5;					// 设置页音量调整步长
	std::vector<std::vector<int>> window_resolutions = {
		{ 1280, 720 }, { 1600, 900 }, { 1920, 1080 }
	};

	// 键位绑定（主键位，空字符串表示仅使用固定备用键/鼠标）
	std::string key_left = "a";
	std::string key_right = "d";
	std::string key_jump = "w";
	std::string key_dash = "s";
	std::string key_attack = "";
	std::string key_skill = "e";
	std::string key_pause = "escape";

	// 角色差异：基础属性、成长倍率与主动技能（顺序与 PlayerName 一致）
	std::vector<int> char_base_hp = { 75, 70, 100, 90, 80, 115 };
	std::vector<int> char_base_attack = { 8, 11, 7, 9, 10, 6 };
	std::vector<float> char_move_speed = { 340.0f, 315.0f, 285.0f, 320.0f, 300.0f, 265.0f };
	std::vector<float> char_growth_hp_mult = { 0.9f, 0.9f, 1.2f, 1.1f, 0.95f, 1.3f };
	std::vector<float> char_growth_attack_mult = { 1.15f, 1.25f, 0.9f, 1.0f, 1.15f, 0.85f };
	std::vector<std::string> char_skill_names = {
		u8"连闪", u8"重斩", u8"战吼", u8"旋风斩", u8"居合", u8"金钟罩"
	};
	std::vector<float> char_skill_cd = { 8.0f, 10.0f, 18.0f, 12.0f, 10.0f, 16.0f };
	std::vector<float> char_skill_damage_mult = { 1.8f, 3.0f, 0.0f, 1.6f, 2.8f, 0.0f };
	std::vector<float> char_skill_duration = { 0.30f, 0.35f, 8.0f, 0.50f, 0.25f, 5.0f };
	std::vector<float> char_skill_reach_mult = { 1.0f, 1.4f, 0.0f, 2.2f, 2.8f, 0.0f };
	std::vector<float> char_skill_bonus = { 0.0f, 0.0f, 0.30f, 0.0f, 0.0f, 0.70f };
	std::vector<float> char_skill_impulse = { 900.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

	// 关卡可拾取临时增益（[类型,x,y]，类型 0=攻击 1=移速 2=减伤）
	std::vector<std::vector<float>> level_pickups = {
		{ 0, 2996.0f, -757.0f, 1, -7458.0f, -1628.0f, 2, 4678.0f, -1197.0f },
		{ 0, 1131.0f, 468.0f, 1, 6654.0f, -355.0f, 2, 10427.0f, 389.0f },
		{ 0, 1131.0f, 468.0f, 1, 6828.0f, 554.0f, 2, 10427.0f, 389.0f },
		{ 0, 1131.0f, 468.0f, 1, 6736.0f, 553.0f, 2, 9989.0f, -948.0f }
	};
	std::vector<std::string> pickup_names = { u8"力量药剂", u8"疾风药剂", u8"铁壁药剂" };
	std::vector<std::string> pickup_assets = { "red_spider_lily", "lotus", "mushroom4" };
	std::vector<std::vector<int>> pickup_tints = {
		{ 255, 160, 160 }, { 150, 230, 255 }, { 180, 200, 255 }
	};
	std::vector<float> pickup_magnifications = { 1.1f, 1.8f, 2.2f };
	float pickup_radius = 70.0f;
	float pickup_attack_mult = 0.5f;
	float pickup_attack_duration = 12.0f;
	float pickup_speed_mult = 0.25f;
	float pickup_speed_duration = 10.0f;
	float pickup_guard_reduction = 0.5f;
	float pickup_guard_duration = 10.0f;
	float pickup_toast_duration = 2.5f;

	// 关卡目标与评分规则
	std::vector<std::string> level_objectives = {
		u8"击败 10 名敌人并抵达左侧出口",
		u8"击败 15 名敌人并抵达右侧出口",
		u8"击败 20 名敌人并抵达右侧出口",
		u8"击败终点 Boss"
	};
	std::vector<int> level_required_kills = { 10, 15, 20, 0 };
	int score_time_points = 40;
	int score_damage_points = 30;
	int score_kill_points = 30;
	float score_time_par = 600.0f;
	float score_time_penalty_per_sec = 0.2f;
	float score_damage_penalty_per_point = 0.25f;
	float score_kill_points_per_kill = 0.5f;
	int rank_s = 90;
	int rank_a = 75;
	int rank_b = 60;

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
					if (!color.is_array() || color.empty()) return;
					std::vector<int> rgb;
					for (const auto& c : color) {
						if (!c.is_number_integer()) return;
						rgb.push_back(c.get<int>());
					}
					parsed.push_back(rgb);
				}
				if (!parsed.empty()) value = parsed;
			};
			auto set_nested_float_array = [&](const char* key, std::vector<std::vector<float>>& value) {
				if (!j.contains(key) || !j[key].is_array()) return;
				std::vector<std::vector<float>> parsed;
				for (const auto& row : j[key]) {
					if (!row.is_array()) return;
					std::vector<float> vals;
					for (const auto& item : row) {
						if (!item.is_number()) return;
						vals.push_back(item.get<float>());
					}
					parsed.push_back(vals);
				}
				if (!parsed.empty()) value = parsed;
			};
			auto set_string_array = [&](const char* key, std::vector<std::string>& value) {
				if (!j.contains(key) || !j[key].is_array()) return;
				std::vector<std::string> parsed;
				for (const auto& item : j[key]) {
					if (!item.is_string()) return;
					parsed.push_back(item.get<std::string>());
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

			set_int("window_width", window_width);
			set_int("window_height", window_height);
			set_bool("fullscreen", fullscreen);
			set_int("volume_step", volume_step);
			set_tint_array("window_resolutions", window_resolutions);
			set_string("key_left", key_left);
			set_string("key_right", key_right);
			set_string("key_jump", key_jump);
			set_string("key_dash", key_dash);
			set_string("key_attack", key_attack);
			set_string("key_skill", key_skill);
			set_string("key_pause", key_pause);

			set_int_array("char_base_hp", char_base_hp);
			set_int_array("char_base_attack", char_base_attack);
			set_float_array("char_move_speed", char_move_speed);
			set_float_array("char_growth_hp_mult", char_growth_hp_mult);
			set_float_array("char_growth_attack_mult", char_growth_attack_mult);
			set_string_array("char_skill_names", char_skill_names);
			set_float_array("char_skill_cd", char_skill_cd);
			set_float_array("char_skill_damage_mult", char_skill_damage_mult);
			set_float_array("char_skill_duration", char_skill_duration);
			set_float_array("char_skill_reach_mult", char_skill_reach_mult);
			set_float_array("char_skill_bonus", char_skill_bonus);
			set_float_array("char_skill_impulse", char_skill_impulse);

			set_nested_float_array("level_pickups", level_pickups);
			set_string_array("pickup_names", pickup_names);
			set_string_array("pickup_assets", pickup_assets);
			set_tint_array("pickup_tints", pickup_tints);
			set_float_array("pickup_magnifications", pickup_magnifications);
			set_float("pickup_radius", pickup_radius);
			set_float("pickup_attack_mult", pickup_attack_mult);
			set_float("pickup_attack_duration", pickup_attack_duration);
			set_float("pickup_speed_mult", pickup_speed_mult);
			set_float("pickup_speed_duration", pickup_speed_duration);
			set_float("pickup_guard_reduction", pickup_guard_reduction);
			set_float("pickup_guard_duration", pickup_guard_duration);
			set_float("pickup_toast_duration", pickup_toast_duration);

			set_string_array("level_objectives", level_objectives);
			set_int_array("level_required_kills", level_required_kills);
			set_int("score_time_points", score_time_points);
			set_int("score_damage_points", score_damage_points);
			set_int("score_kill_points", score_kill_points);
			set_float("score_time_par", score_time_par);
			set_float("score_time_penalty_per_sec", score_time_penalty_per_sec);
			set_float("score_damage_penalty_per_point", score_damage_penalty_per_point);
			set_float("score_kill_points_per_kill", score_kill_points_per_kill);
			set_int("rank_s", rank_s);
			set_int("rank_a", rank_a);
			set_int("rank_b", rank_b);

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

	// 角色安全取值（角色索引 0~5；越界回退到第 0 个）
	template <typename T>
	static T pick_char(const std::vector<T>& values, int idx, T fallback) {
		if (idx < 0 || idx >= (int)values.size()) return fallback;
		return values[idx];
	}
	int get_char_base_hp(int idx) const { return pick_char(char_base_hp, idx, 75); }
	int get_char_base_attack(int idx) const { return pick_char(char_base_attack, idx, 8); }
	float get_char_move_speed(int idx) const {
		float v = pick_char(char_move_speed, idx, 300.0f);
		return v > 50.0f ? v : 300.0f;
	}
	float get_char_growth_hp_mult(int idx) const { return pick_char(char_growth_hp_mult, idx, 1.0f); }
	float get_char_growth_attack_mult(int idx) const { return pick_char(char_growth_attack_mult, idx, 1.0f); }
	std::string get_char_skill_name(int idx) const {
		return pick_char(char_skill_names, idx, std::string(u8"技能"));
	}
	float get_char_skill_cd(int idx) const {
		float v = pick_char(char_skill_cd, idx, 10.0f);
		return v > 0.2f ? v : 10.0f;
	}
	float get_char_skill_damage_mult(int idx) const { return pick_char(char_skill_damage_mult, idx, 0.0f); }
	float get_char_skill_duration(int idx) const {
		float v = pick_char(char_skill_duration, idx, 0.3f);
		return v > 0.05f ? v : 0.3f;
	}
	float get_char_skill_reach_mult(int idx) const { return pick_char(char_skill_reach_mult, idx, 1.0f); }
	float get_char_skill_bonus(int idx) const { return pick_char(char_skill_bonus, idx, 0.0f); }
	float get_char_skill_impulse(int idx) const { return pick_char(char_skill_impulse, idx, 0.0f); }

	const std::vector<float>& get_level_pickups(int level_number) const {
		static const std::vector<float> empty;
		int idx = level_index(level_number, level_pickups.size());
		return idx < 0 ? empty : level_pickups[idx];
	}
	std::string get_pickup_name(int type) const {
		return pick_char(pickup_names, type, std::string(u8"增益"));
	}
	std::string get_level_objective(int level_number) const {
		int idx = level_index(level_number, level_objectives.size());
		if (idx < 0) return std::string(u8"抵达出口");
		return level_objectives[idx];
	}
	int get_level_required_kills(int level_number) const {
		int idx = level_index(level_number, level_required_kills.size());
		return idx < 0 ? 0 : std::max(0, level_required_kills[idx]);
	}

	void save(const std::string& path) const {
		nlohmann::json j;
		j["enemy_hitstop"] = enemy_hitstop;
		j["enemy_death_hitstop"] = enemy_death_hitstop;
		j["player_hitstop"] = player_hitstop;
		j["player_death_hitstop"] = player_death_hitstop;
		j["enemy_shake"] = enemy_shake;
		j["enemy_death_shake"] = enemy_death_shake;
		j["player_shake"] = player_shake;
		j["player_death_shake"] = player_death_shake;
		j["enemy_shake_duration"] = enemy_shake_duration;
		j["player_shake_duration"] = player_shake_duration;
		j["hit_flash_time"] = hit_flash_time;
		j["combo_window"] = combo_window;
		j["combo_time_scale"] = combo_time_scale;
		j["combo_damage_1"] = combo_damage_1;
		j["combo_damage_2"] = combo_damage_2;
		j["camera_follow_speed"] = camera_follow_speed;
		j["camera_lookahead"] = camera_lookahead;
		j["camera_vertical_deadzone"] = camera_vertical_deadzone;
		j["music_volume"] = music_volume;
		j["sfx_volume"] = sfx_volume;
		j["vsync"] = vsync;
		j["target_fps"] = target_fps;
		j["power_saving"] = power_saving;
		j["window_width"] = window_width;
		j["window_height"] = window_height;
		j["fullscreen"] = fullscreen;
		j["volume_step"] = volume_step;
		j["window_resolutions"] = window_resolutions;
		j["key_left"] = key_left;
		j["key_right"] = key_right;
		j["key_jump"] = key_jump;
		j["key_dash"] = key_dash;
		j["key_attack"] = key_attack;
		j["key_skill"] = key_skill;
		j["key_pause"] = key_pause;
		j["level_enemy_hp_mult"] = level_enemy_hp_mult;
		j["level_enemy_attack_mult"] = level_enemy_attack_mult;
		j["death_buff_max_count"] = death_buff_max_count;
		j["death_buff_hp"] = death_buff_hp;
		j["death_buff_attack"] = death_buff_attack;
		j["player_level_hp_bonus"] = player_level_hp_bonus;
		j["player_level_attack_bonus"] = player_level_attack_bonus;
		j["drop_heal_chance"] = drop_heal_chance;
		j["drop_heal_amount"] = drop_heal_amount;
		j["drop_heal_lifetime"] = drop_heal_lifetime;
		j["drop_heal_max_active"] = drop_heal_max_active;
		j["drop_heal_pickup_radius"] = drop_heal_pickup_radius;
		j["drop_heal_asset"] = drop_heal_asset;
		j["drop_heal_magnification"] = drop_heal_magnification;
		j["boss_enabled"] = boss_enabled;
		j["boss_level"] = boss_level;
		j["boss_spawn"] = boss_spawn;
		j["boss_asset"] = boss_asset;
		j["boss_max_hp"] = boss_max_hp;
		j["boss_attack"] = boss_attack;
		j["boss_magnification"] = boss_magnification;
		j["boss_animation_frame_delta"] = boss_animation_frame_delta;
		j["boss_hurt_box"] = boss_hurt_box;
		j["boss_hit_box"] = boss_hit_box;
		j["boss_walk_speed"] = boss_walk_speed;
		j["boss_pursuit_speed"] = boss_pursuit_speed;
		j["boss_attack_distance"] = boss_attack_distance;
		j["boss_pursuit_distance"] = boss_pursuit_distance;
		j["boss_max_pursuit_distance"] = boss_max_pursuit_distance;
		j["boss_attack_cd"] = boss_attack_cd;
		j["boss_phase_thresholds"] = boss_phase_thresholds;
		j["boss_phase_attack_mult"] = boss_phase_attack_mult;
		j["boss_phase_speed_mult"] = boss_phase_speed_mult;
		j["boss_phase_attack_cd"] = boss_phase_attack_cd;
		j["boss_phase_tints"] = boss_phase_tints;
		j["boss_phase_shake"] = boss_phase_shake;
		j["boss_phase_hitstop"] = boss_phase_hitstop;
		j["boss_hp_bar_width"] = boss_hp_bar_width;
		j["boss_hp_bar_height"] = boss_hp_bar_height;
		j["boss_hp_bar_top"] = boss_hp_bar_top;
		j["boss_orb_asset"] = boss_orb_asset;
		j["boss_orb_magnification"] = boss_orb_magnification;
		j["boss_orb_count"] = boss_orb_count;
		j["boss_orb_radius"] = boss_orb_radius;
		j["boss_orb_speed"] = boss_orb_speed;
		j["boss_drop_guaranteed"] = boss_drop_guaranteed;
		j["char_base_hp"] = char_base_hp;
		j["char_base_attack"] = char_base_attack;
		j["char_move_speed"] = char_move_speed;
		j["char_growth_hp_mult"] = char_growth_hp_mult;
		j["char_growth_attack_mult"] = char_growth_attack_mult;
		j["char_skill_names"] = char_skill_names;
		j["char_skill_cd"] = char_skill_cd;
		j["char_skill_damage_mult"] = char_skill_damage_mult;
		j["char_skill_duration"] = char_skill_duration;
		j["char_skill_reach_mult"] = char_skill_reach_mult;
		j["char_skill_bonus"] = char_skill_bonus;
		j["char_skill_impulse"] = char_skill_impulse;
		j["level_pickups"] = level_pickups;
		j["pickup_names"] = pickup_names;
		j["pickup_assets"] = pickup_assets;
		j["pickup_tints"] = pickup_tints;
		j["pickup_magnifications"] = pickup_magnifications;
		j["pickup_radius"] = pickup_radius;
		j["pickup_attack_mult"] = pickup_attack_mult;
		j["pickup_attack_duration"] = pickup_attack_duration;
		j["pickup_speed_mult"] = pickup_speed_mult;
		j["pickup_speed_duration"] = pickup_speed_duration;
		j["pickup_guard_reduction"] = pickup_guard_reduction;
		j["pickup_guard_duration"] = pickup_guard_duration;
		j["pickup_toast_duration"] = pickup_toast_duration;
		j["level_objectives"] = level_objectives;
		j["level_required_kills"] = level_required_kills;
		j["score_time_points"] = score_time_points;
		j["score_damage_points"] = score_damage_points;
		j["score_kill_points"] = score_kill_points;
		j["score_time_par"] = score_time_par;
		j["score_time_penalty_per_sec"] = score_time_penalty_per_sec;
		j["score_damage_penalty_per_point"] = score_damage_penalty_per_point;
		j["score_kill_points_per_kill"] = score_kill_points_per_kill;
		j["rank_s"] = rank_s;
		j["rank_a"] = rank_a;
		j["rank_b"] = rank_b;

		std::ofstream out(path);
		if (!out.is_open()) return;
		out << j.dump(2) << "\n";
	}
};
