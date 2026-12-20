#include "item.h"
#include "res_mgr.h"

Item::Item(Vector2 p) {
	pos = p;
	block_box = CollisionMgr::instance()->creat();
	block_box->set_layer_src(CollisionLayer::None);
	block_box->set_layer_dst(CollisionLayer::Item);
}

Item::Item(std::string name, Vector2 p) {
	this->name = name;
    pos = p;

	init();
}

Item::Item(nlohmann::json& json) {
    if (json.contains("name")) {
        name = json["name"].get<std::string>();
    }
    else {
        name = "unknown_item";
        SDL_Log("Item name ERROR");
    }
    if (json.contains("pos")) {
        pos = Vector2(json["pos"][0].get<float>(), json["pos"][1].get<float>());
    }
    else {
        pos = Vector2(0.0f, 0.0f);
        SDL_Log("Item pos Error : name = %s", name.c_str());
    }
    if (json.contains("is_block")) {
        is_block = json["is_block"].get<bool>();
    }
    else {
        is_block = false;
        SDL_Log("Item is_block Error : name = %s", name.c_str());
    }
    if (json.contains("block_box_size")) {
        block_box_size = Vector2(json["block_box_size"][0].get<float>(), json["block_box_size"][1].get<float>());
    }
    else {
        block_box_size = Vector2(0.0f, 0.0f);
        SDL_Log("Item block_box_size Error : name = %s", name.c_str());
    }
    if (json.contains("animation_magnification")) {
        animation_magnification = json["animation_magnification"].get<float>();
    }
    else {
        animation_magnification = 1.0f;
        SDL_Log("Item animation_magnification Error : name = %s", name.c_str());
    }
    if (json.contains("animation_frame_delta")) {
        animation_frame_delta = json["animation_frame_delta"];
    }
    else {
        animation_frame_delta = 0.1f;
        SDL_Log("Item animation_frame_delta Error : name = %s", name.c_str());
    }

    init();
}

Item::~Item() {
	CollisionMgr::instance()->destory(block_box);
    delete animation;
}

void Item::init() {
	if (!animation) {
		animation = ResMgr::instance()->copy_animation(name);
	}
    if (animation) {
        animation->set_size(animation_magnification);
        animation->set_interval(animation_frame_delta);
    }

	// 子类可能在 init 前已设置 block_box 尺寸（stone/tree 等），复用已有碰撞箱避免覆盖
	bool had_box = (block_box != nullptr);
	Vector2 preset_size = had_box ? block_box->get_size() : Vector2(0, 0);
	if (!block_box) {
		block_box = CollisionMgr::instance()->creat();
	}
	block_box->set_layer_src(CollisionLayer::None);
	block_box->set_layer_dst(CollisionLayer::Item);
	block_box->set_enabled(is_block);

	// 编辑模式：未指定尺寸时使用动画尺寸；已有预设置尺寸则保留
    if (block_box_size == Vector2(0,0)) {
        if (had_box && preset_size.x > 0 && preset_size.y > 0) {
            block_box_size = preset_size;
        }
        else if (animation) {
            block_box_size = animation->get_size();
        }
    }

	block_box->set_size(block_box_size);
}

void Item::on_update(float delta) {
	if (!animation) return;
	animation->set_pos(pos);
	animation->on_update(delta);

	Vector2 pos_box{
		pos.x,
		pos.y - block_box->get_size().y / 2
	};
	block_box->set_pos(pos_box);
}

void Item::on_render(Camera& camera) {
	if (!animation) return;
	Vector2 draw_size = animation->get_size();
	Vector2 center{ pos.x, pos.y - draw_size.y / 2 };
	if (!camera.is_rect_visible(center, draw_size)) return;
	animation->on_render(camera, is_facing_right);
}

nlohmann::json Item::to_json() const {
	return nlohmann::json{
		{"name", name},
		{"pos", {pos.x, pos.y}},
		{"is_block", is_block},
		{"block_box_size", {block_box_size.x, block_box_size.y}},
		{"animation_magnification", animation_magnification},
		{"animation_frame_delta", animation_frame_delta}
	};
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
