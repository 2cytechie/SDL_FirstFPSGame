#include "collision_mgr.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

CollisionMgr::CollisionMgr() = default;

CollisionMgr::~CollisionMgr() = default;

double max(double a, double b) {
	return a > b ? a : b;
}

double min(double a, double b) {
	return a > b ? b : a;
}

CollisionBox* CollisionMgr::creat() {
	CollisionBox* collision_box = new CollisionBox();

	collision_box_list.push_back(collision_box);

	return collision_box;
}

void CollisionMgr::destory(CollisionBox* collision_box) {
	collision_box_list.erase(std::remove(collision_box_list.begin(), 
		collision_box_list.end(), collision_box), collision_box_list.end());

	delete collision_box;
}

void CollisionMgr::process_collide() {
	// 均匀网格空间划分（宽相位），替代原先的全量 O(n²) 两两遍历
	constexpr float CELL_SIZE = 256.0f;
	auto cell_key = [](int cx, int cy) -> int64_t {
		return (static_cast<int64_t>(cx) << 32) ^ static_cast<uint32_t>(cy);
	};
	auto cell_coord = [](float v) -> int {
		return static_cast<int>(std::floor(v / CELL_SIZE));
	};

	std::unordered_map<int64_t, std::vector<CollisionBox*>> grid;
	grid.reserve(collision_box_list.size());
	for (CollisionBox* box : collision_box_list) {
		if (!box || !box->enabled) continue;
		// 空层碰撞箱不参与任何匹配
		if (box->layer_src == CollisionLayer::None && box->layer_dst == CollisionLayer::None) continue;
		float half_w = std::max(0.0f, box->size.x) * 0.5f;
		float half_h = std::max(0.0f, box->size.y) * 0.5f;
		int min_cx = cell_coord(box->pos.x - half_w);
		int max_cx = cell_coord(box->pos.x + half_w);
		int min_cy = cell_coord(box->pos.y - half_h);
		int max_cy = cell_coord(box->pos.y + half_h);
		for (int cx = min_cx; cx <= max_cx; cx++) {
			for (int cy = min_cy; cy <= max_cy; cy++) {
				grid[cell_key(cx, cy)].push_back(box);
			}
		}
	}

	std::unordered_set<CollisionBox*> tested;
	for (CollisionBox* collision_box_src : collision_box_list) {
		if (!collision_box_src || !collision_box_src->enabled || collision_box_src->layer_dst == CollisionLayer::None) continue;
		// 自身 src/dst 均为空，无法匹配任何目标
		if (collision_box_src->layer_src == CollisionLayer::None && collision_box_src->layer_dst == CollisionLayer::None) continue;

		float half_w = std::max(0.0f, collision_box_src->size.x) * 0.5f;
		float half_h = std::max(0.0f, collision_box_src->size.y) * 0.5f;
		int min_cx = cell_coord(collision_box_src->pos.x - half_w);
		int max_cx = cell_coord(collision_box_src->pos.x + half_w);
		int min_cy = cell_coord(collision_box_src->pos.y - half_h);
		int max_cy = cell_coord(collision_box_src->pos.y + half_h);

		tested.clear();
		for (int cx = min_cx; cx <= max_cx; cx++) {
			for (int cy = min_cy; cy <= max_cy; cy++) {
				auto it = grid.find(cell_key(cx, cy));
				if (it == grid.end()) continue;
				for (CollisionBox* collision_box_dst : it->second) {
					if (!collision_box_dst || !collision_box_dst->enabled || collision_box_dst == collision_box_src) continue;
					if (collision_box_src->layer_dst != collision_box_dst->layer_src) continue;
					if (!tested.insert(collision_box_dst).second) continue;

					// AABB 相交检测（与原先闭区间判定等价）
					bool is_collide_x = std::abs(collision_box_src->pos.x - collision_box_dst->pos.x) <=
						(collision_box_src->size.x + collision_box_dst->size.x) * 0.5f;
					bool is_collide_y = std::abs(collision_box_src->pos.y - collision_box_dst->pos.y) <=
						(collision_box_src->size.y + collision_box_dst->size.y) * 0.5f;

					if (is_collide_x && is_collide_y && collision_box_dst->on_collide)
					{
						collision_box_dst->on_collide(collision_box_src);
					}
				}
			}
		}
	}
}

bool CollisionMgr::has_ground_ahead(const Vector2& feet_pos, float half_width, float dir, float probe_distance) {
	float probe_x = feet_pos.x + dir * (half_width + probe_distance);
	for (CollisionBox* box : collision_box_list) {
		if (!box || !box->enabled) continue;
		// 跳过空层与禁用碰撞箱；地形碰撞箱：layer_src = None, layer_dst = Item
		if (box->layer_src != CollisionLayer::None || box->layer_dst != CollisionLayer::Item) continue;
		float top = box->pos.y - box->size.y / 2;
		float left = box->pos.x - box->size.x / 2;
		float right = box->pos.x + box->size.x / 2;
		if (probe_x >= left && probe_x <= right && top >= feet_pos.y - 40.0f && top <= feet_pos.y + 16.0f) {
			return true;
		}
	}
	return false;
}

void CollisionMgr::on_debug_render(Camera& camera) {
	for (CollisionBox* collision_box : collision_box_list)
	{
		SDL_Rect rect{
			collision_box->pos.x - collision_box->size.x / 2,
			collision_box->pos.y - collision_box->size.y / 2,
			collision_box->size.x,
			collision_box->size.y
		};
		SDL_Color color = collision_box->enabled ? SDL_Color{ 255, 195, 195,255 } : SDL_Color{ 115, 115, 175,255 };
		camera.draw_rect(&rect, color);
	}
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
