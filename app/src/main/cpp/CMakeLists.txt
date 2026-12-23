cmake_minimum_required(VERSION 3.18.1)
project(ZeldaNaviQuest LANGUAGES C CXX)

# -----------------------------------------------------------------------------------------
# Zelda Navi's Quest - Android port (The Soim)
#
#   game/   original C++ engine + game code of Zelda Navi's Quest (Vincent Jouillat), with the
#           small documented changes listed in PORT_NOTES.md / patches/android-port.diff
#   port/   Android port layer (SDL2 display + input, touch controls, gamepad, port UI)
#   third_party/  SDL2, SDL2_image (libpng), SDL2_mixer (libxmp for the .it music) - vendored
#
# The same sources also build on desktop Linux (-DZNSQ_LINUX_TEST=ON) which is how the port code is
# verified without a device.
# -----------------------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/game/*.cpp")
set(PORT_SOURCES
    port/PortCore.cpp port/PortDisplay.cpp port/PortInput.cpp port/PortTouch.cpp
    port/PortUi.cpp port/PortContext.cpp port/PortMain.cpp port/gfx_compat.cpp)

if(ANDROID)
    # ---- vendored SDL2 stack, linked statically into libmain.so except SDL2 itself (JNI) ----
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/SDL2 SDL2-build)

    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    # SDL2_image: libpng backend on purpose (keeps palette PNGs palettised exactly like SDL 1.2 did,
    # so the game's blue colour-key behaves like in the original)
    set(SDL2IMAGE_VENDORED ON CACHE BOOL "" FORCE)
    set(SDL2IMAGE_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_BACKEND_STB OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_BACKEND_WIC OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_BACKEND_IMAGEIO OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_PNG ON CACHE BOOL "" FORCE)
    set(SDL2IMAGE_PNG_SAVE OFF CACHE BOOL "" FORCE)
    foreach(fmt AVIF BMP GIF JPG JXL LBM PCX PNM QOI SVG TGA TIF WEBP XCF XPM XV)
        set(SDL2IMAGE_${fmt} OFF CACHE BOOL "" FORCE)
    endforeach()
    set(SDL2IMAGE_BMP ON CACHE BOOL "" FORCE)
    add_subdirectory(third_party/SDL2_image SDL2_image-build)

    # SDL2_mixer: sound effects (WAV, always built in) + libxmp (MIT) for the .it modules used as music
    set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_WAVE ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_MOD ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_MOD_XMP ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_MOD_MODPLUG OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_VORBIS "" CACHE STRING "" FORCE)
    foreach(fmt FLAC GME MIDI MP3 OPUS WAVPACK)
        set(SDL2MIXER_${fmt} OFF CACHE BOOL "" FORCE)
    endforeach()
    add_subdirectory(third_party/SDL2_mixer SDL2_mixer-build)

    add_library(main SHARED ${GAME_SOURCES} ${PORT_SOURCES})
    target_link_libraries(main PRIVATE SDL2_image::SDL2_image-static SDL2_mixer::SDL2_mixer-static SDL2::SDL2 log android)
    target_compile_options(main PRIVATE -O2 -fexceptions -frtti -Wno-deprecated-declarations -Wno-narrowing)
    target_include_directories(main PRIVATE port/include port game)
else()
    # ---- desktop Linux verification build (system SDL2) ----
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    set(TEST_SOURCES "")
    add_executable(znsq_linux ${GAME_SOURCES} ${PORT_SOURCES} port/PortTest.cpp)
    target_compile_definitions(znsq_linux PRIVATE ZNSQ_TEST_HOOKS=1)
    target_include_directories(znsq_linux PRIVATE port/include port game ${SDL2_INCLUDE_DIRS})
    target_link_libraries(znsq_linux PRIVATE ${SDL2_LIBRARIES} SDL2_image SDL2_mixer)
    target_compile_options(znsq_linux PRIVATE -O1 -g -Wall -Wno-deprecated-declarations -Wno-narrowing -Wno-unused-but-set-variable)
endif()
