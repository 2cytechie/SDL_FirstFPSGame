#pragma once

#include <SDL.h>
#include <SDL_mixer.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "singleton.h"
#include "animation.h"

class ResMgr : public Singleton<ResMgr>
{
    friend Singleton<ResMgr>;
public:
    void load(SDL_Renderer* renderer);
    void release();

    Mix_Chunk* find_audio(const std::string& name);
    Mix_Music* find_music(const std::string& name);
    Animation* find_animation(const std::string& name);
    Animation* copy_animation(const std::string& name);

    // 音频播放接口：音效走通道池，音乐走 Mix_LoadMUS
    int play_sfx(const std::string& name, int loops = 0, int channel = -1);
    int play_sfx_on_channel(const std::string& name, int channel, int loops = 0);
    int play_music(const std::string& name, int loops = -1);
    void stop_channel(int channel);
    void stop_music();

    // 音乐/音效分轨音量（0~100）与全局静音
    void set_music_volume(int percent);
    void set_sfx_volume(int percent);
    int get_music_volume() const { return music_volume_percent; }
    int get_sfx_volume() const { return sfx_volume_percent; }
    void toggle_mute();
    void set_muted(bool flag);
    bool is_muted() const { return muted; }

private:
    ResMgr();
    ~ResMgr();

    void apply_volumes();

private:
    std::unordered_map<std::string, Mix_Chunk*> audio_pool;
    std::unordered_map<std::string, Mix_Music*> music_pool;
    std::unordered_map<std::string, Animation*> animation_pool;
    std::vector<SDL_Texture*> owned_textures;

    int music_volume_percent = 100;
    int sfx_volume_percent = 100;
    bool muted = false;
    int next_sfx_channel = 0;
    static constexpr int SFX_CHANNEL_COUNT = 16;
};
