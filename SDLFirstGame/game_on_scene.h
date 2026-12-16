#pragma once

#include "scene.h"
#include "level.h"

class GameOnScene : public Scene {
public:
	GameOnScene();
	~GameOnScene();
	void on_enter();
	void on_update(float delta);
	void on_render(Camera& camera);
	void on_input(const SDL_Event& msg);
	void on_exit();

	void set_level(int n) { level_num = n; }
	void set_playtest(bool flag) { playtest = flag; }
	bool is_playtest() const { return playtest; }

private:
	int level_num = 1;
	bool playtest = false;		// 从编辑器进入的试玩模式

};
