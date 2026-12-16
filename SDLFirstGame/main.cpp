#define SDL_MAIN_HANDLED

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <SDL_mixer.h>

#include <chrono>
#include <thread>
#include <cstdlib>
#include <ctime>

#include "vector2.h"
#include "res_mgr.h"
#include "camera.h"
#include "animation.h"
#include "scene_mgr.h"
#include "menu_scene.h"
#include "game_on_scene.h"
#include "instruction_scene.h"
#include "game_over_scene.h"
#include "exit_scene.h"
#include "edit_scene.h"
#include "victory_scene.h"
#include "game_config.h"


const bool DEBUG = false;


static void scene_init() {
    SceneMgr::instance()->add(SceneMgr::SceneType::Menu, new MenuScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::GameOn, new GameOnScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::PlayingInstrution, new InstructionScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::GameOver, new GameOverScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Exit, new ExitScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Edit, new EditScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Victory, new VictoryScene());

    SceneMgr::instance()->set_current_scene(SceneMgr::SceneType::Menu);
}

int main(int argc, char** argv)
{
    using namespace std::chrono;

    // 初始化
    srand(static_cast<unsigned>(time(nullptr)));
    SDL_Init(SDL_INIT_EVERYTHING);
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG);
    Mix_Init(MIX_INIT_MP3);
    TTF_Init();

    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);

    // 先加载配置，以便按 vsync 设置创建渲染器
    GameConfig::instance().load("resources/config.json");
    const GameConfig& config = GameConfig::instance();

    SDL_Window* window = SDL_CreateWindow(u8"《SDLFirstGame》",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN);

    Uint32 renderer_flags = SDL_RENDERER_ACCELERATED;
    if (config.vsync) {
        renderer_flags |= SDL_RENDERER_PRESENTVSYNC;
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, renderer_flags);
    if (!renderer && config.vsync) {
        // 某些驱动/无头环境不支持垂直同步，回退为普通渲染器
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    }

    // 禁用输入法
    SDL_StopTextInput();

    // 加载数据
    ResMgr::instance()->load(renderer);
    ResMgr::instance()->set_music_volume(config.music_volume);
    ResMgr::instance()->set_sfx_volume(config.sfx_volume);
    scene_init();
    
    Camera* camera = new Camera(renderer);
    SDL_Event event;
    bool is_quit = false;

    // 播放背景音乐（Mix_LoadMUS）
    ResMgr::instance()->play_music("bgm", -1);

    // 帧率策略：vsync 由 SDL_RenderPresent 控制节奏；否则按 target_fps 睡眠等待。
    // 省电模式把目标帧率上限降至 60 FPS，target_fps <= 0 表示不限制。
    int effective_fps = config.target_fps;
    if (config.power_saving) {
        effective_fps = (effective_fps > 0) ? (effective_fps < 60 ? effective_fps : 60) : 60;
    }
    if (effective_fps > 1000) {
        effective_fps = 1000;
    }
    const bool use_frame_limit = !config.vsync && effective_fps > 0;
    const nanoseconds frame_duration = use_frame_limit
        ? nanoseconds(1000000000LL / effective_fps)
        : nanoseconds(0);
    steady_clock::time_point last_tick = steady_clock::now();

    while (!is_quit)
    {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                is_quit = true;
            }
            // M 键全局静音（编辑器内 M 保留为放置物件快捷键）
            if (event.type == SDL_KEYDOWN && !event.key.repeat &&
                event.key.keysym.sym == SDLK_m &&
                SceneMgr::instance()->get_scene_type() != SceneMgr::SceneType::Edit) {
                ResMgr::instance()->toggle_mute();
                continue;
            }
            SceneMgr::instance()->on_input(event);
            if (!is_quit) {
                is_quit = (SceneMgr::instance()->get_scene_type() == SceneMgr::SceneType::Exit);
            }
        }
        steady_clock::time_point frame_start = steady_clock::now();
        duration<float> delta = duration<float>(frame_start - last_tick);
        // 限制单帧时间，避免窗口拖动/卡顿后出现巨额步长导致穿墙或动画瞬移
        constexpr float MAX_DELTA = 0.05f;
        float delta_seconds = delta.count() > MAX_DELTA ? MAX_DELTA : delta.count();
          
        // 更新游戏数据
        SceneMgr::instance()->on_update(delta_seconds);
        camera->on_update(delta_seconds);

        // 清除上一次数据并渲染
        SDL_RenderClear(renderer);
        SceneMgr::instance()->on_render(*camera);
        SDL_RenderPresent(renderer);

        last_tick = frame_start;
        if (use_frame_limit) {
            nanoseconds sleep_duration = frame_duration - (steady_clock::now() - frame_start);
            if (sleep_duration > nanoseconds(0)) {
                std::this_thread::sleep_for(sleep_duration);
            }
        }
    }

    // 释放资源
    delete camera;
    ResMgr::instance()->release();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    TTF_Quit();
    Mix_Quit();
    IMG_Quit();
    SDL_Quit();

    return 0;
}