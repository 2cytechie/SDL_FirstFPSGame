#pragma once

#include "camera.h"
#include "singleton.h"
#include "collision_box.h"

#include <SDL.h>

class CollisionMgr :public Singleton<CollisionMgr> {
	friend Singleton<CollisionMgr>;

public:
	CollisionBox* creat();
	void destory(CollisionBox* collision);
	void process_collide();
	// 检测指定朝向前方是否有可站立地面（用于防止地面敌人走出平台）
	bool has_ground_ahead(const Vector2& feet_pos, float half_width, float dir, float probe_distance = 24.0f);			// 检测碰撞
	void on_debug_render(Camera& camera);

private:
	CollisionMgr();
	~CollisionMgr();

	std::vector<CollisionBox*> collision_box_list;

};