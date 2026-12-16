#pragma once

#include "singleton.h"
#include "player.h"
#include "enemy.h"
#include "item.h"
#include "level.h"
#include <vector>

class Boss;

class LevelMgr : public Singleton<LevelMgr> {
	friend Singleton<LevelMgr>;
public:
	void select_player(int select);
	void destory_enemy(Enemy* enemy);
	void queue_enemy_death(Enemy* enemy);	// 延迟到本帧更新结束后再销毁，避免在自身状态更新中析构
	void remove_enemy(Enemy* enemy);		// 仅移除，不触发死亡事件（编辑模式使用）
	void destory_item(Item* item);
	void destory();

	// 击杀掉落回血物
	void spawn_heal_drop(const Vector2& pos);
	void update_heal_drops(float delta);
	void render_heal_drops(Camera& camera);
	void clear_heal_drops();

	// 关卡可拾取临时增益
	void spawn_level_pickups(int n);
	void update_pickups(float delta);
	void render_pickups(Camera& camera);
	void clear_pickups();

	// 第 4 关 Boss 生成（非编辑模式且配置开启）
	void spawn_boss();
	Boss* get_boss() { return boss; }

	Player* get_player();

	// 编辑器模式
	void add_enemy(Enemy* enemy) {
		enemy_list.push_back(enemy);
	}
	void add_item(Item* item) {
        item_list.push_back(item);
	}
	// 清空当前关卡的敌人与物件（保留关卡对象，供编辑器撤销/重做使用）
	void clear_objects();

	// 关卡元数据（出生点 / 摄像机边界）
	Vector2 get_spawn_point() const;
	void set_spawn_point(const Vector2& p);
	LevelBounds get_level_bounds() const;
	void set_level_bounds(const LevelBounds& b);
	void recompute_default_bounds();

	// 命中反馈：屏幕震动 + 极短顿帧
	void trigger_hit_feedback(float shake_strength, float hit_stop, float shake_duration = 0.22f);
	bool is_hit_stopped() const {
		return hitstop_timer > 0;
	}

	// 单局统计与关卡目标
	int get_total_kills() const { return total_kills; }
	float get_run_time() const { return run_time; }
	int get_total_damage_taken() const { return damage_taken; }
	int get_total_hits_taken() const { return hits_taken; }
	int get_level_kills() const { return level_kills; }
	int get_current_level_number() const { return current_level_number; }
	void record_player_damage(int amount);
	void reset_run_stats() {
		total_kills = 0;
		run_time = 0;
		damage_taken = 0;
		hits_taken = 0;
		level_kills = 0;
	}
	std::vector<Enemy*> get_enemy_list() {
		return enemy_list;
	}
	std::vector<Item*> get_item_list() {
		return item_list;
	}
	bool check_win() {
		if (is_win) {
			is_win = false;
			return true;
		}
		return false;
	}

	void load_level(int n);
	void hide_level_name() {
		show_level_name = false;
	}
	
	void on_input(const SDL_Event& msg);
	void on_update(float delta);
	void on_render(Camera & camera);

private:
	LevelMgr();

	~LevelMgr();

	bool is_win = false;
	
	Player* player = nullptr;
	std::vector<Enemy*> enemy_list;
	std::vector<Item*> item_list;
	std::vector<Enemy*> pending_remove_enemies;

	Timer timer_show_name;
	bool show_level_name = true;
	Animation* background = nullptr;
	Text* level_name = nullptr;					// 关卡名字
	Level* current_level = nullptr;				// 当前关卡
	Camera* active_camera = nullptr;			// 当前渲染使用的摄像机
	float hitstop_timer = 0;					// 命中顿帧剩余时间
	int total_kills = 0;						// 单局击杀数
	float run_time = 0;							// 单局用时（秒）
	int damage_taken = 0;						// 单局累计受伤（HP 损失）
	int hits_taken = 0;							// 单局受击次数
	int level_kills = 0;						// 当前关卡击杀数（目标判定）
	int current_level_number = 1;				// 当前关卡序号
	TTF_Font* hud_font = nullptr;				// 目标 HUD 字体
	Text hud_objective;							// 关卡目标提示

	struct HealDrop {
		Vector2 pos;
		int heal = 0;
		float age = 0.0f;
		float lifetime = 0.0f;
		Animation* animation = nullptr;
	};
	std::vector<HealDrop> heal_drops;

	struct Pickup {
		int type = 0;
		Vector2 pos;
		float age = 0.0f;
		SDL_Color tint{ 255, 255, 255, 255 };
		Animation* animation = nullptr;
	};
	std::vector<Pickup> pickups;
	Boss* boss = nullptr;

	void separate_enemies();					// 敌人之间相互分离，避免堆叠
	void render_objective_hud(Camera& camera);

};
