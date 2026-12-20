#include "res_mgr.h"
#include <SDL_image.h>
#include <string>
#include <filesystem>

// 从原始表面生成全白 RGB + 原 alpha 的剪影纹理，供受击闪白按像素叠加
static SDL_Texture* create_flash_texture(SDL_Renderer* renderer, SDL_Surface* source) {
    SDL_Surface* mask = SDL_ConvertSurfaceFormat(source, SDL_PIXELFORMAT_RGBA32, 0);
    if (!mask) return nullptr;
    if (SDL_LockSurface(mask) != 0) {
        SDL_FreeSurface(mask);
        return nullptr;
    }
    Uint32* pixels = static_cast<Uint32*>(mask->pixels);
    const SDL_PixelFormat* fmt = mask->format;
    for (int i = 0; i < mask->w * mask->h; i++) {
        Uint32 alpha = pixels[i] & fmt->Amask;
        pixels[i] = alpha | fmt->Rmask | fmt->Gmask | fmt->Bmask;
    }
    SDL_UnlockSurface(mask);
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, mask);
    SDL_FreeSurface(mask);
    if (texture) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }
    return texture;
}

Mix_Chunk* ResMgr::find_audio(const std::string& name)
{
    auto it = audio_pool.find(name);
    return it == audio_pool.end() ? nullptr : it->second;
}

Mix_Music* ResMgr::find_music(const std::string& name)
{
    auto it = music_pool.find(name);
    return it == music_pool.end() ? nullptr : it->second;
}

int ResMgr::play_sfx(const std::string& name, int loops, int channel)
{
    if (muted) return -1;
    Mix_Chunk* chunk = find_audio(name);
    if (!chunk) return -1;
    int target = channel;
    if (target < 0) {
        // 音效通道池：优先寻找空闲通道，全忙时按轮转复用
        for (int i = 0; i < SFX_CHANNEL_COUNT; i++) {
            if (!Mix_Playing(i)) {
                target = i;
                break;
            }
        }
        if (target < 0) {
            target = next_sfx_channel;
            next_sfx_channel = (next_sfx_channel + 1) % SFX_CHANNEL_COUNT;
        }
    }
    if (target < 0 || target >= SFX_CHANNEL_COUNT) return -1;
    Mix_Volume(target, sfx_volume_percent * MIX_MAX_VOLUME / 100);
    return Mix_PlayChannel(target, chunk, loops);
}

int ResMgr::play_sfx_on_channel(const std::string& name, int channel, int loops)
{
    if (muted) return -1;
    if (channel < 0 || channel >= SFX_CHANNEL_COUNT) return -1;
    Mix_Chunk* chunk = find_audio(name);
    if (!chunk) return -1;
    Mix_Volume(channel, sfx_volume_percent * MIX_MAX_VOLUME / 100);
    return Mix_PlayChannel(channel, chunk, loops);
}

int ResMgr::play_music(const std::string& name, int loops)
{
    Mix_Music* music = find_music(name);
    if (!music) return -1;
    Mix_VolumeMusic(muted ? 0 : music_volume_percent * MIX_MAX_VOLUME / 100);
    return Mix_PlayMusic(music, loops);
}

void ResMgr::stop_channel(int channel)
{
    if (channel >= 0 && channel < SFX_CHANNEL_COUNT) {
        Mix_HaltChannel(channel);
    }
}

void ResMgr::stop_music()
{
    Mix_HaltMusic();
}

void ResMgr::apply_volumes()
{
    Mix_VolumeMusic(muted ? 0 : music_volume_percent * MIX_MAX_VOLUME / 100);
    for (int i = 0; i < SFX_CHANNEL_COUNT; i++) {
        Mix_Volume(i, muted ? 0 : sfx_volume_percent * MIX_MAX_VOLUME / 100);
    }
}

void ResMgr::set_music_volume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    music_volume_percent = percent;
    apply_volumes();
}

void ResMgr::set_sfx_volume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    sfx_volume_percent = percent;
    apply_volumes();
}

void ResMgr::toggle_mute()
{
    set_muted(!muted);
}

void ResMgr::set_muted(bool flag)
{
    muted = flag;
    apply_volumes();
    SDL_Log("Audio muted: %s", muted ? "on" : "off");
}

void ResMgr::release()
{
    stop_music();
    for (int i = 0; i < SFX_CHANNEL_COUNT; i++) {
        Mix_HaltChannel(i);
    }
    for (auto& [name, chunk] : audio_pool) {
        if (chunk) Mix_FreeChunk(chunk);
    }
    audio_pool.clear();
    for (auto& [name, music] : music_pool) {
        if (music) Mix_FreeMusic(music);
    }
    music_pool.clear();
    for (auto& [name, animation] : animation_pool) {
        delete animation;
    }
    animation_pool.clear();
    for (SDL_Texture* texture : owned_textures) {
        if (texture) SDL_DestroyTexture(texture);
    }
    owned_textures.clear();
}

Animation* ResMgr::copy_animation(const std::string& name)
{
    if (animation_pool.find(name) == animation_pool.end()) {
        SDL_Log("animation name ERROR: name = %s", name.c_str());
        return nullptr;
    }
    return animation_pool[name]->copy();
}

Animation* ResMgr::find_animation(const std::string& name) {
    if (animation_pool.find(name) == animation_pool.end()) {
        SDL_Log("animation name ERROR: name = %s", name.c_str());
        return nullptr;
    }
    return animation_pool[name];
}

ResMgr::ResMgr() = default;

ResMgr::~ResMgr() = default;

void ResMgr::load(SDL_Renderer* renderer)
{
    using namespace std::filesystem;

    Mix_AllocateChannels(SFX_CHANNEL_COUNT);
    apply_volumes();

    for (const auto& entry : directory_iterator("resources")) {
        // resources 文件夹下的文件夹
        if (entry.is_directory()) {
            // pixelfx 精灵表由 ParticleMgr 按需加载，不走通用动画资源表
            if (entry.path().filename() == "fx") continue;
            const bool is_character_dir = entry.path().filename() == "player" || entry.path().filename() == "monster";
            for (const auto& file : directory_iterator(entry.path())) {
                // 文件里的文件是一个普通文件
                if (file.is_regular_file()) {
                    const path& file_path = file.path();
                    if (file_path.extension() == ".png") {
                        SDL_Texture* flash_texture = nullptr;
                        SDL_Texture* texture = nullptr;
                        if (is_character_dir) {
                            SDL_Surface* surface = IMG_Load(file_path.u8string().c_str());
                            if (!surface) {
                                SDL_Log("Failed to load image: %s", file_path.u8string().c_str());
                                continue;
                            }
                            texture = SDL_CreateTextureFromSurface(renderer, surface);
                            if (texture) {
                                flash_texture = create_flash_texture(renderer, surface);
                            }
                            SDL_FreeSurface(surface);
                        }
                        else {
                            texture = IMG_LoadTexture(renderer, file_path.u8string().c_str());
                        }
                        if (!texture) {
                            if (flash_texture) SDL_DestroyTexture(flash_texture);
                            continue;
                        }
                        owned_textures.push_back(texture);
                        if (flash_texture) owned_textures.push_back(flash_texture);

                        std::string file_name = file_path.stem().string();
                        Animation* animation = new Animation();

                        // 查找 @ 符号的位置
                        size_t at_pos = file_name.find('@');
                        if (at_pos != std::string::npos && at_pos < file_name.length() - 1) {
                            // 提取 @ 符号  前面作为 key 后面的部分作为帧数
                            std::string key = file_name.substr(0, at_pos);
                            int animation_frame = std::stoi(file_name.substr(at_pos + 1));
                            animation->load(texture, animation_frame, flash_texture);
                            animation_pool[key] = animation;
                        }
                        else {
                            // 没找到 @ 符号
                            animation->load(texture, 1, flash_texture);
                            animation_pool[file_name] = animation;
                        }
                    }
                    else if (file_path.extension() == ".gif") {
                        IMG_Animation* animation_JPG = IMG_LoadAnimation(file_path.u8string().c_str());
                        if (!animation_JPG) continue;
                        Animation* animation = new Animation();
                        std::vector<SDL_Texture*> textures;

                        for (int i = 0; i < animation_JPG->count; i++) {
                            SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, animation_JPG->frames[i]);
                            if (!texture) continue;
                            textures.push_back(texture);
                            owned_textures.push_back(texture);
                        }

                        if (!textures.empty()) {
                            animation->load(textures, *animation_JPG->delays / 1000.0f);
                            animation_pool[file_path.stem().u8string()] = animation;
                        }
                        else {
                            delete animation;
                        }

                        IMG_FreeAnimation(animation_JPG);
                    }
                    else if (file_path.extension() == ".mp3")
                    {
                        std::string stem = file_path.stem().u8string();
                        if (stem == "bgm") {
                            // 背景音乐走 Mix_LoadMUS，不占用音效通道
                            Mix_Music* music = Mix_LoadMUS(file_path.u8string().c_str());
                            if (music) music_pool[stem] = music;
                        }
                        else {
                            Mix_Chunk* audio = Mix_LoadWAV(file_path.u8string().c_str());
                            if (audio) audio_pool[stem] = audio;
                        }
                    }
                    else if (file_path.extension() == ".wav") {
                        Mix_Chunk* audio = Mix_LoadWAV(file_path.u8string().c_str());
                        if (audio) audio_pool[file_path.stem().u8string()] = audio;
                    }

                }
            }
        }
    }
}
// Build note 2026-12-20: force MSVC incremental rebuild after GameConfig out-of-line split
