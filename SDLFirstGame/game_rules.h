#pragma once

#include <algorithm>
#include <cmath>

// 纯逻辑规则：评分、成长取整与评级，供游戏与轻量单元测试共用（不依赖 SDL）
struct ScoreParams {
	int time_points = 40;
	int damage_points = 30;
	int kill_points = 30;
	float time_par = 600.0f;				// 标准用时（秒），超出开始扣分
	float time_penalty = 0.2f;				// 超时每秒扣分
	float damage_penalty = 0.25f;			// 每点受伤扣分
	float kill_points_per_kill = 0.5f;		// 每击杀得分
};

struct ScoreBreakdown {
	int time_score = 0;
	int kill_score = 0;
	int damage_score = 0;
	int total = 0;
};

inline ScoreBreakdown compute_score(float time_seconds, int kills, int damage_taken, const ScoreParams& p) {
	ScoreBreakdown out;
	if (time_seconds < 0.0f) time_seconds = 0.0f;
	if (kills < 0) kills = 0;
	if (damage_taken < 0) damage_taken = 0;

	float late = std::max(0.0f, time_seconds - p.time_par);
	int time_penalty = (int)std::floor(late * std::max(0.0f, p.time_penalty));
	out.time_score = std::max(0, std::min(p.time_points, p.time_points - time_penalty));

	int kill_raw = (int)std::floor(kills * std::max(0.0f, p.kill_points_per_kill));
	out.kill_score = std::max(0, std::min(p.kill_points, kill_raw));

	int damage_penalty = (int)std::lround(damage_taken * std::max(0.0f, p.damage_penalty));
	out.damage_score = std::max(0, std::min(p.damage_points, p.damage_points - damage_penalty));

	out.total = out.time_score + out.kill_score + out.damage_score;
	return out;
}

inline char rank_for_score(int total, int rank_s, int rank_a, int rank_b) {
	if (total >= rank_s) return 'S';
	if (total >= rank_a) return 'A';
	if (total >= rank_b) return 'B';
	return 'C';
}

inline int scaled_growth(int bonus, float mult) {
	int value = (int)std::lround((double)bonus * (double)mult);
	return value < 0 ? 0 : value;
}
