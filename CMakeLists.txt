cmake_minimum_required(VERSION 3.16)
project(SDLFirstGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 复用现有源码目录；新增 .cpp 会自动纳入构建
file(GLOB SDL_FIRST_GAME_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame/*.cpp"
)

add_executable(SDLFirstGame ${SDL_FIRST_GAME_SOURCES})

target_include_directories(SDLFirstGame PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame"
    "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame/Thirdparty/nlohmann"
)

if(MSVC)
    target_compile_options(SDLFirstGame PRIVATE /utf-8)
endif()

# 优先使用 pkg-config（Linux 开发包），否则尝试 SDL2 CMake config 包（如 vcpkg）
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2_PKGCONFIG IMPORTED_TARGET
        sdl2 SDL2_image SDL2_mixer SDL2_ttf
    )
endif()

if(TARGET PkgConfig::SDL2_PKGCONFIG)
    target_link_libraries(SDLFirstGame PRIVATE PkgConfig::SDL2_PKGCONFIG)
else()
    find_package(SDL2 CONFIG REQUIRED)
    find_package(SDL2_image CONFIG REQUIRED)
    find_package(SDL2_mixer CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    target_link_libraries(SDLFirstGame PRIVATE
        SDL2::SDL2
        SDL2_image::SDL2_image
        SDL2_mixer::SDL2_mixer
        SDL2_ttf::SDL2_ttf
    )
    if(TARGET SDL2::SDL2main)
        target_link_libraries(SDLFirstGame PRIVATE SDL2::SDL2main)
    endif()
endif()

find_package(Threads REQUIRED)
target_link_libraries(SDLFirstGame PRIVATE Threads::Threads)
if(UNIX AND NOT APPLE)
    target_link_libraries(SDLFirstGame PRIVATE m)
endif()

# 将现有资源目录复制到可执行文件旁，便于直接从构建目录运行（不改动仓库内资源）
add_custom_command(TARGET SDLFirstGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame/resources"
        "$<TARGET_FILE_DIR:SDLFirstGame>/resources"
    COMMENT "Copying game resources next to executable"
)

# 轻量核心逻辑测试（不依赖 SDL，只使用标准库与 header-only 逻辑）
include(CTest)
if(BUILD_TESTING)
    add_executable(SDLFirstGameTests tests/test_core.cpp SDLFirstGame/game_config.cpp)
    target_include_directories(SDLFirstGameTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame"
        "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame/Thirdparty/nlohmann"
    )
    if(MSVC)
        target_compile_options(SDLFirstGameTests PRIVATE /utf-8)
    endif()
    add_test(NAME core_rules COMMAND SDLFirstGameTests
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/SDLFirstGame")
endif()
