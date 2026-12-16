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
    return audio_pool[name];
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
                        Animation* animation = new Animation();
                        std::vector<SDL_Texture*> textures;

                        for (int i = 0; i < animation_JPG->count; i++) {
                            SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, animation_JPG->frames[i]);
                            textures.push_back(texture);
                        }

                        animation->load(textures, *animation_JPG->delays / 1000.0f);
                        animation_pool[file_path.stem().u8string()] = animation;

                        IMG_FreeAnimation(animation_JPG);
                    }
                    else if (file_path.extension() == ".mp3")
                    {
                        Mix_Chunk* audio = Mix_LoadWAV(file_path.u8string().c_str());
                        audio_pool[file_path.stem().u8string()] = audio;
                    }
                    else if (file_path.extension() == ".wav") {
                        Mix_Chunk* audio = Mix_LoadWAV(file_path.u8string().c_str());
                        audio_pool[file_path.stem().u8string()] = audio;
                    }

                }
            }
        }
    }
}