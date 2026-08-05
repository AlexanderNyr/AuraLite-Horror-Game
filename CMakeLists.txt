cmake_minimum_required(VERSION 3.16)
project(AnxietyHorror LANGUAGES C CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ANXIETYHORROR_WARNINGS "Enable useful compiler warnings" ON)
option(ANXIETYHORROR_USE_VENDORED_SDL
       "Build SDL2 from third_party/SDL2 instead of a system package or FetchContent" OFF)
option(ANXIETYHORROR_ALLOW_FETCHCONTENT
       "Allow downloading SDL2 with CMake FetchContent when no selected local dependency is available" ON)

set(GAME_SOURCES
    src/main.cpp
    src/game.cpp
    src/renderer.cpp
    src/procedural.cpp
    src/camera.cpp
    src/ui.cpp
    src/localization.cpp
    src/audio.cpp
    src/save_system.cpp
    src/settings_system.cpp
    src/progression.cpp
)

function(configure_common_target target_name)
    target_include_directories(${target_name} PRIVATE src)
    target_compile_features(${target_name} PRIVATE cxx_std_17)

    if(ANXIETYHORROR_WARNINGS)
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /W4 /permissive-)
            target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
        else()
            target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
endfunction()

function(add_vendored_sdl2)
    set(_sdl_dir "${CMAKE_SOURCE_DIR}/third_party/SDL2")
    if(NOT EXISTS "${_sdl_dir}/CMakeLists.txt")
        message(FATAL_ERROR
            "ANXIETYHORROR_USE_VENDORED_SDL=ON, but ${_sdl_dir}/CMakeLists.txt was not found. "
            "Clone SDL 2.28.5 there or configure with -DANXIETYHORROR_USE_VENDORED_SDL=OFF.")
    endif()

    message(STATUS "Using vendored SDL2 from ${_sdl_dir}")
    set(SDL_TEST OFF CACHE BOOL "Build SDL test programs" FORCE)
    add_subdirectory("${_sdl_dir}" "${CMAKE_BINARY_DIR}/SDL2")
endfunction()

function(fetch_sdl2)
    if(NOT ANXIETYHORROR_ALLOW_FETCHCONTENT)
        message(FATAL_ERROR
            "SDL2 was not found and network fetching is disabled. Install a system SDL2 package, "
            "enable ANXIETYHORROR_ALLOW_FETCHCONTENT, or use -DANXIETYHORROR_USE_VENDORED_SDL=ON.")
    endif()

    message(STATUS "SDL2 not found locally. Fetching SDL2 2.28.5...")
    include(FetchContent)
    FetchContent_Declare(
        SDL2
        URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.28.5.zip
        URL_HASH SHA256=9f7f2f3024df8fb6f54ca5906ef55fe8724443ebc07f4192123c4d2b43e95caf
    )
    FetchContent_MakeAvailable(SDL2)
endfunction()

if(ANDROID)
    message(STATUS "Building AnxietyHorror for Android / OpenGL ES 3.2")

    # Android always builds a shared SDL2 library for SDLActivity. The vendored
    # path is opt-in so a checkout does not silently change a normal build.
    set(SDL_SHARED ON CACHE BOOL "Build shared SDL2 library" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "Build static SDL2 library" FORCE)
    if(ANXIETYHORROR_USE_VENDORED_SDL)
        add_vendored_sdl2()
        set(SDL2_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third_party/SDL2")
    else()
        fetch_sdl2()
        set(SDL2_SOURCE_DIR "${sdl2_SOURCE_DIR}")
    endif()

    add_library(main SHARED ${GAME_SOURCES})
    configure_common_target(main)

    target_include_directories(main PRIVATE "${SDL2_SOURCE_DIR}/include")

    target_link_libraries(main PRIVATE
        GLESv3
        log
        android
        SDL2
    )
else()
    message(STATUS "Building AnxietyHorror for desktop / OpenGL 4.5")

    add_executable(AnxietyHorror
        ${GAME_SOURCES}
        third_party/glad/src/glad.c
    )
    configure_common_target(AnxietyHorror)
    target_include_directories(AnxietyHorror PRIVATE third_party/glad/include)

    # Resolution order is explicit: selected vendored checkout, system SDL2,
    # then FetchContent only when it is permitted by the configure options.
    if(ANXIETYHORROR_USE_VENDORED_SDL)
        set(SDL_SHARED OFF CACHE BOOL "Build shared SDL2 library" FORCE)
        set(SDL_STATIC ON CACHE BOOL "Build static SDL2 library" FORCE)
        set(SDL_EVENTS ON CACHE BOOL "Enable events" FORCE)
        set(SDL_VIDEO ON CACHE BOOL "Enable video" FORCE)
        set(SDL_AUDIO ON CACHE BOOL "Enable audio for procedural horror synth" FORCE)
        set(SDL_RENDER OFF CACHE BOOL "Disable SDL 2D renderer API" FORCE)
        add_vendored_sdl2()
        if(TARGET SDL2-static)
            target_link_libraries(AnxietyHorror PRIVATE SDL2-static)
        else()
            target_link_libraries(AnxietyHorror PRIVATE SDL2)
        endif()
    else()
        find_package(SDL2 CONFIG QUIET)
        if(TARGET SDL2::SDL2)
            message(STATUS "SDL2 found via config package")
            target_link_libraries(AnxietyHorror PRIVATE SDL2::SDL2)
        else()
            find_package(SDL2 QUIET)
            if(SDL2_FOUND)
                message(STATUS "SDL2 found via CMake module")
                target_include_directories(AnxietyHorror PRIVATE ${SDL2_INCLUDE_DIRS})
                target_link_libraries(AnxietyHorror PRIVATE ${SDL2_LIBRARIES})
            else()
                set(SDL_SHARED OFF CACHE BOOL "Build shared SDL library" FORCE)
                set(SDL_STATIC ON CACHE BOOL "Build static SDL library" FORCE)
                set(SDL_TEST OFF CACHE BOOL "Build SDL test programs" FORCE)
                set(SDL_EVENTS ON CACHE BOOL "Enable events" FORCE)
                set(SDL_VIDEO ON CACHE BOOL "Enable video" FORCE)
                set(SDL_AUDIO ON CACHE BOOL "Enable audio for procedural horror synth" FORCE)
                set(SDL_RENDER OFF CACHE BOOL "Disable SDL 2D renderer API" FORCE)
                fetch_sdl2()
                if(TARGET SDL2-static)
                    target_link_libraries(AnxietyHorror PRIVATE SDL2-static)
                else()
                    target_link_libraries(AnxietyHorror PRIVATE SDL2)
                endif()
            endif()
        endif()
    endif()

    find_package(OpenGL REQUIRED)
    target_link_libraries(AnxietyHorror PRIVATE OpenGL::GL)

    if(UNIX AND NOT APPLE)
        target_link_libraries(AnxietyHorror PRIVATE ${CMAKE_DL_LIBS} pthread)
    endif()

    if(WIN32)
        target_link_libraries(AnxietyHorror PRIVATE user32 gdi32 winmm imm32 ole32 oleaut32 shell32 version uuid setupapi)
    endif()

    add_custom_command(TARGET AnxietyHorror POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/lang
                $<TARGET_FILE_DIR:AnxietyHorror>/lang
        COMMENT "Copying .lang localization files next to the executable")
endif()

include(CTest)
if(BUILD_TESTING AND NOT ANDROID)
    add_executable(AnxietyHorrorCoreTests
        tests/test_core.cpp
        src/localization.cpp
        src/save_system.cpp
        src/settings_system.cpp
        src/progression.cpp
    )
    target_include_directories(AnxietyHorrorCoreTests PRIVATE src)
    target_compile_features(AnxietyHorrorCoreTests PRIVATE cxx_std_17)
    if(ANXIETYHORROR_WARNINGS)
        if(MSVC)
            target_compile_options(AnxietyHorrorCoreTests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(AnxietyHorrorCoreTests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    add_test(NAME core_logic COMMAND AnxietyHorrorCoreTests)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME localization_parity
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/check_lang_parity.py
                    ${CMAKE_SOURCE_DIR}/lang
        )
    else()
        message(STATUS "Python3 not found: localization_parity test is unavailable")
    endif()
endif()
