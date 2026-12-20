#include "game_config.h"

#include <utility>

GameConfig& GameConfig::instance() {
	static GameConfig config;
	return config;
}

void GameConfig::load(const std::string& path) {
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
			if (!parsed.empty()) value = std::move(parsed);
		};
		auto set_int_array = [&](const char* key, std::vector<int>& value) {
			if (!j.contains(key) || !j[key].is_array()) return;
			std::vector<int> parsed;
			for (const auto& item : j[key]) {
				if (!item.is_number_integer()) return;
				parsed.push_back(item.get<int>());
			}
			if (!parsed.empty()) value = std::move(parsed);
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
			if (!parsed.empty()) value = std::move(parsed);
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
			if (!parsed.empty()) value = std::move(parsed);
		};
		auto set_string_array = [&](const char* key, std::vector<std::string>& value) {
			if (!j.contains(key) || !j[key].is_array()) return;
			std::vector<std::string> parsed;
			for (const auto& item : j[key]) {
				if (!item.is_string()) return;
				parsed.push_back(item.get<std::string>());
			}
			if (!parsed.empty()) value = std::move(parsed);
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

void GameConfig::save(const std::string& path) const {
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
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
