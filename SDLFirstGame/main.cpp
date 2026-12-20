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
#include "settings_scene.h"
#include "game_config.h"
#include "input_mgr.h"
#include "window_mgr.h"


const bool DEBUG = false;


static void scene_init() {
    SceneMgr::instance()->add(SceneMgr::SceneType::Menu, new MenuScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::GameOn, new GameOnScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::PlayingInstrution, new InstructionScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::GameOver, new GameOverScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Exit, new ExitScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Edit, new EditScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Victory, new VictoryScene());
    SceneMgr::instance()->add(SceneMgr::SceneType::Settings, new SettingsScene());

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

    // 先加载配置，以便按窗口/显示设置创建窗口与渲染器
    GameConfig::instance().load("resources/config.json");
    const GameConfig& config = GameConfig::instance();

    int win_w = config.window_width > 320 ? config.window_width : 1280;
    int win_h = config.window_height > 180 ? config.window_height : 720;
    Uint32 window_flags = SDL_WINDOW_SHOWN;
    if (config.fullscreen) {
        window_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
    SDL_Window* window = SDL_CreateWindow(u8"《SDLFirstGame》",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        win_w, win_h, window_flags);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        // 某些驱动/无头环境不支持硬件加速，回退为软件渲染器
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    WindowMgr::instance().init(window, renderer);

    // 禁用输入法
    SDL_StopTextInput();

    // 加载数据
    ResMgr::instance()->load(renderer);
    ResMgr::instance()->set_music_volume(config.music_volume);
    ResMgr::instance()->set_sfx_volume(config.sfx_volume);
    InputManager::instance()->init();
    scene_init();
    
    Camera* camera = new Camera(renderer);
    SDL_Event event;
    bool is_quit = false;

    // 播放背景音乐（Mix_LoadMUS）
    ResMgr::instance()->play_music("bgm", -1);

    steady_clock::time_point last_tick = steady_clock::now();

    while (!is_quit)
    {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                is_quit = true;
            }
            InputManager::instance()->process_event(event);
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
        InputManager::instance()->update();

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
        InputManager::instance()->end_frame();

        // 帧率策略每帧读取配置：设置页切换 VSync 后立即生效，失败时回退到目标帧率限速
        const GameConfig& cfg_now = GameConfig::instance();
        bool vsync_active = cfg_now.vsync && WindowMgr::instance().is_vsync_applied();
        int effective_fps = cfg_now.target_fps;
        if (cfg_now.power_saving) {
            effective_fps = (effective_fps > 0) ? (effective_fps < 60 ? effective_fps : 60) : 60;
        }
        if (effective_fps > 1000) {
            effective_fps = 1000;
        }
        bool use_frame_limit = !vsync_active && effective_fps > 0;
        if (use_frame_limit) {
            nanoseconds frame_duration(1000000000LL / effective_fps);
            nanoseconds sleep_duration = frame_duration - (steady_clock::now() - frame_start);
            if (sleep_duration > nanoseconds(0)) {
                std::this_thread::sleep_for(sleep_duration);
            }
        }

        last_tick = frame_start;
    }

    // 释放资源
    InputManager::instance()->shutdown();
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
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
