#include "game_on_scene.h"
#include "level_mgr.h"

#include "scene_mgr.h"
#include "projectile_mgr.h"
#include "particle_mgr.h"

GameOnScene::GameOnScene() = default;

GameOnScene::~GameOnScene() = default;

void GameOnScene::on_enter() {
	LevelMgr::instance()->load_level(level_num);
	if (playtest) {
		LevelMgr::instance()->hide_level_name();
	}
	// 编辑器试玩时玩家曾被关闭重力，进入正式关卡需要恢复
	if (LevelMgr::instance()->get_player()) {
		LevelMgr::instance()->get_player()->set_gravity_enabled(true);
	}
}

void GameOnScene::on_update(float delta) {
	LevelMgr::instance()->on_update(delta);
	// 启用碰撞箱
	if (!LevelMgr::instance()->is_hit_stopped()) {
		CollisionMgr::instance()->process_collide();
		ProjectileMgr::instance()->on_update(delta);
	}
	ParticleMgr::instance()->on_update(delta);

	if (LevelMgr::instance()->check_win()) {
		if (playtest) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
			return;
		}
		// 通关第 4 关进入通关结算页
		if (level_num >= 4) {
			SceneMgr::instance()->switch_to(SceneMgr::SceneType::Victory);
			return;
		}
		level_num++;
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::GameOn);
		if (DEBUG) {
			SDL_Log("Next level");
		}
	}
}

void GameOnScene::on_render(Camera& camera) {
	LevelMgr::instance()->on_render(camera);
	ProjectileMgr::instance()->on_render(camera);
	ParticleMgr::instance()->on_render(camera);

	// DEBUG 碰撞箱
	if (DEBUG) {
		CollisionMgr::instance()->on_debug_render(camera);
	}
}

void GameOnScene::on_input(const SDL_Event& msg) {
	// 试玩模式下按 ESC 返回编辑器
	if (playtest && msg.type == SDL_KEYDOWN && msg.key.keysym.sym == SDLK_ESCAPE) {
		SceneMgr::instance()->switch_to(SceneMgr::SceneType::Edit);
		return;
	}

	LevelMgr::instance()->on_input(msg);
}

void GameOnScene::on_exit() {
	playtest = false;
	LevelMgr::instance()->destory();
}