#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "game_config.h"
#include "game_rules.h"

static int failures = 0;

#define CHECK(cond, msg) do { \
	if (!(cond)) { std::printf("FAIL: %s\n", msg); failures++; } \
	else { std::printf("PASS: %s\n", msg); } \
} while (0)

int main() {
	GameConfig cfg;
	cfg.load("resources/config.json");

	// 配置加载：难度、成长、角色、掉落、Boss、拾取与评分
	CHECK(cfg.level_enemy_hp_mult.size() == 4 && std::fabs(cfg.level_enemy_hp_mult[3] - 2.0f) < 0.001f, "enemy hp multipliers loaded");
	CHECK(cfg.level_enemy_attack_mult.size() == 4 && std::fabs(cfg.level_enemy_attack_mult[1] - 1.15f) < 0.001f, "enemy attack multipliers loaded");
	CHECK(cfg.player_level_hp_bonus.size() == 4 && cfg.get_player_hp_bonus(4) == 115, "player hp bonus loaded");
	CHECK(cfg.player_level_attack_bonus.size() == 4 && cfg.get_player_attack_bonus(3) == 16, "player attack bonus loaded");
	CHECK(cfg.char_base_hp.size() == 6 && cfg.char_base_attack.size() == 6, "character base stats count = 6");
	CHECK(cfg.char_skill_names.size() == 6 && cfg.get_char_skill_name(0) == u8"连闪", "character skill names loaded");
	CHECK(cfg.char_skill_cd.size() == 6 && cfg.get_char_skill_cd(2) > 10.0f, "character skill cooldown loaded");
	CHECK(cfg.pickup_assets.size() == 3 && cfg.pickup_tints.size() == 3, "pickup definitions loaded");
	CHECK(cfg.level_pickups.size() == 4 && cfg.level_pickups[0].size() % 3 == 0 && cfg.level_pickups[0].size() >= 3, "level pickup spawn table loaded");
	CHECK(cfg.level_objectives.size() == 4 && cfg.level_required_kills.size() == 4, "level objectives and kill quotas loaded");
	CHECK(cfg.drop_heal_chance > 0.0f && cfg.drop_heal_max_active > 0, "drop rules loaded");
	CHECK(cfg.boss_enabled && cfg.boss_max_hp > 0 && cfg.boss_phase_thresholds.size() == 2, "boss config loaded");
	CHECK(cfg.window_resolutions.size() >= 2 && cfg.window_width > 0 && cfg.window_height > 0, "window settings loaded");
	CHECK(!cfg.key_left.empty() && !cfg.key_skill.empty() && !cfg.key_pause.empty(), "key bindings loaded");

	// 评分规则：基础分、超时扣分、受伤扣分、击杀得分、评级边界
	ScoreParams p;
	p.time_points = cfg.score_time_points;
	p.damage_points = cfg.score_damage_points;
	p.kill_points = cfg.score_kill_points;
	p.time_par = cfg.score_time_par;
	p.time_penalty = cfg.score_time_penalty_per_sec;
	p.damage_penalty = cfg.score_damage_penalty_per_point;
	p.kill_points_per_kill = cfg.score_kill_points_per_kill;

	ScoreBreakdown s0 = compute_score(0.0f, 0, 0, p);
	CHECK(s0.time_score == 40 && s0.kill_score == 0 && s0.damage_score == 30 && s0.total == 70, "score: base breakdown");
	ScoreBreakdown s1 = compute_score(300.0f, 60, 0, p);
	CHECK(s1.time_score == 40 && s1.kill_score == 30 && s1.damage_score == 30 && s1.total == 100, "score: full marks");
	ScoreBreakdown s2 = compute_score(700.0f, 20, 60, p);
	CHECK(s2.time_score == 20 && s2.kill_score == 10 && s2.damage_score == 15 && s2.total == 45, "score: late/20kills/60damage");
	ScoreBreakdown s3 = compute_score(9999.0f, 9999, 9999, p);
	CHECK(s3.time_score == 0 && s3.kill_score == 30 && s3.damage_score == 0 && s3.total == 30, "score: floors and caps");
	CHECK(compute_score(100.0f, 10, 0, p).total >= compute_score(800.0f, 10, 0, p).total, "score: faster time not worse");
	CHECK(compute_score(300.0f, 10, 0, p).total >= compute_score(300.0f, 10, 60, p).total, "score: less damage not worse");
	CHECK(compute_score(300.0f, 30, 0, p).total >= compute_score(300.0f, 5, 0, p).total, "score: more kills not worse");
	CHECK(rank_for_score(100, cfg.rank_s, cfg.rank_a, cfg.rank_b) == 'S', "rank: S");
	CHECK(rank_for_score(90, cfg.rank_s, cfg.rank_a, cfg.rank_b) == 'S', "rank: S boundary");
	CHECK(rank_for_score(80, cfg.rank_s, cfg.rank_a, cfg.rank_b) == 'A', "rank: A");
	CHECK(rank_for_score(70, cfg.rank_s, cfg.rank_a, cfg.rank_b) == 'B', "rank: B");
	CHECK(rank_for_score(59, cfg.rank_s, cfg.rank_a, cfg.rank_b) == 'C', "rank: C");

	// 角色差异化成长公式
	CHECK(scaled_growth(25, 0.9f) == 22 && scaled_growth(115, 0.9f) == 103, "scaled growth rounding");
	int sprites_hp = cfg.get_char_base_hp(0) + scaled_growth(cfg.get_player_hp_bonus(4), cfg.get_char_growth_hp_mult(0));
	int sprites_atk = cfg.get_char_base_attack(0) + scaled_growth(cfg.get_player_attack_bonus(4), cfg.get_char_growth_attack_mult(0));
	int soldier_hp = cfg.get_char_base_hp(2) + scaled_growth(cfg.get_player_hp_bonus(4), cfg.get_char_growth_hp_mult(2));
	int martial_hp = cfg.get_char_base_hp(5) + scaled_growth(cfg.get_player_hp_bonus(4), cfg.get_char_growth_hp_mult(5));
	CHECK(sprites_hp == 178 && sprites_atk == 34, "sprites L4 growth values");
	CHECK(soldier_hp == 238 && martial_hp == 264 && sprites_hp != soldier_hp, "characters have distinct growth");
	CHECK(cfg.get_char_base_hp(0) != cfg.get_char_base_hp(5) && cfg.get_char_base_attack(1) != cfg.get_char_base_attack(5), "characters have distinct base stats");

	// 配置写回与重新读取（临时文件，不污染仓库）
	std::filesystem::path tmp = std::filesystem::temp_directory_path() / "sdlfps_test_config.json";
	cfg.save(tmp.string());
	GameConfig cfg2;
	cfg2.load(tmp.string());
	CHECK(cfg2.char_skill_names == cfg.char_skill_names && cfg2.level_pickups == cfg.level_pickups, "config save/load roundtrip");
	CHECK(cfg2.key_left == cfg.key_left && cfg2.window_width == cfg.window_width && cfg2.boss_max_hp == cfg.boss_max_hp, "config save/load settings roundtrip");
	std::error_code ec;
	std::filesystem::remove(tmp, ec);

	std::printf("\nTOTAL FAILURES: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
