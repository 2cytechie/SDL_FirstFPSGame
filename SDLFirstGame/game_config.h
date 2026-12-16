#pragma once

#include <fstream>
#include <string>
#include "json.hpp"

// 战斗表现参数集中配置，可通过 resources/config.json 覆盖默认值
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
		}
		catch (...) {
			// 配置错误时保留默认值
		}
	}
};
