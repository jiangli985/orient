cmake_minimum_required(VERSION 3.10)

project(orient)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(FetchContent)
FetchContent_Declare(raylib GIT_REPOSITORY
        http://47.95.246.101:3000/xinyun/raylib6_2.git # 课程库镜像，下载速度更快
        GIT_TAG trimmed-6.2 # 使用raylib的版本
        )
FetchContent_MakeAvailable(raylib)

add_executable(game
        main.cpp
        audio.cpp
        audio.h
        ui.cpp
        game.cpp
        player.h
        player.cpp
        enemy.h
        enemy.cpp
        attack.h
        attack.cpp
        spellManager.h
        spellManager.cpp
        motion.h
        collision.h
        collision.cpp
)

target_link_libraries(game raylib)

add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/asset" "$<TARGET_FILE_DIR:game>/asset"
        VERBATIM)
