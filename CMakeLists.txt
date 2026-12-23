cmake_minimum_required(VERSION 3.20)
project(pinkie_reborn VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
if(WIN32)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# Menus, window, looks and import are shared by all Reborn ports.
include(cmake/reborn-kit.cmake)
include(cmake/openmpt.cmake)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(NOT REBORN_STATIC)  # packages are built with many compilers, some warn without a reason
        add_compile_options(-Werror)
    endif()
endif()

add_library(pinkie_platform src/platform_paths.cpp)
target_include_directories(pinkie_platform PUBLIC src)

add_library(pinkie_import src/import/adf.cpp src/import/rnc.cpp src/import/disk_set.cpp src/import/game_hunks.cpp src/import/resource_image.cpp src/import/world_resources.cpp src/import/presentation_resources.cpp src/import/install_resources.cpp src/import/user_imports.cpp)
target_include_directories(pinkie_import PUBLIC src)
target_link_libraries(pinkie_import PUBLIC pinkie_platform)
add_executable(pinkie-adf-check src/import/inspect_main.cpp)
target_link_libraries(pinkie-adf-check PRIVATE pinkie_import)
add_executable(pinkie-import src/import/import_main.cpp)
target_link_libraries(pinkie-import PRIVATE pinkie_import)

add_library(pinkie_core src/save_progress.cpp src/assets.cpp src/render.cpp src/player.cpp
                        src/map_presentation.cpp src/title.cpp src/ending.cpp src/boss5.cpp src/boss4.cpp src/boss3.cpp src/boss2.cpp src/boss1.cpp src/boss.cpp src/climber.cpp src/transport.cpp src/drop.cpp src/sentry.cpp src/shocker.cpp src/carrier.cpp src/hunter.cpp src/marker.cpp src/shop.cpp src/shop_actors.cpp src/shop_room.cpp src/shop_exit.cpp src/shop_entry.cpp src/map_screen.cpp src/campaign.cpp src/contacts.cpp src/vehicle_water.cpp src/vehicle_bridge.cpp src/vehicle_weapon.cpp src/display.cpp src/checkpoint.cpp src/portal.cpp src/sfx.cpp src/idle.cpp src/tail.cpp src/walker.cpp src/roamer.cpp src/crusher.cpp src/bouncer.cpp src/egg.cpp src/original_random.cpp src/vehicle.cpp src/gate.cpp src/input.cpp src/replay.cpp src/objects.cpp src/hud.cpp src/flow.cpp
                        src/game_data.cpp src/launch.cpp src/picture.cpp src/headless.cpp)
target_include_directories(pinkie_core PUBLIC src)
target_link_libraries(pinkie_core PUBLIC SDL3::SDL3 pinkie_platform pinkie_import)

add_library(pinkie_audio src/audio.cpp src/soundtrack.cpp)
target_link_libraries(pinkie_audio PUBLIC pinkie_core pinkie_openmpt)

add_executable(pinkie-reborn src/main.cpp src/app.cpp)
reborn_embed(pinkie-reborn pinkie_menu "mascot|resources/menu/mascot.png")
target_link_libraries(pinkie-reborn PRIVATE pinkie_core pinkie_audio pinkie_import reborn::kit)
include(GNUInstallDirs)
reborn_package(pinkie-reborn NAME "Pinkie Reborn" SUMMARY "The Amiga platform game Pinkie from 1994, for the computers of today"
    ICONS packaging/icons LICENSES LICENSE resources/licenses/libopenmpt-BSD.txt resources/licenses/Boost-BSL.txt resources/licenses/RNC-MIT.txt
    WEB_STORE /persist WEB_ENV XDG_DATA_HOME=/persist/data)
if(WIN32)
    install(TARGETS pinkie-import RUNTIME DESTINATION . COMPONENT Game)
elseif(NOT APPLE AND NOT EMSCRIPTEN)
    install(TARGETS pinkie-import RUNTIME DESTINATION bin COMPONENT Game)
endif()
if(NOT APPLE AND NOT EMSCRIPTEN)
    add_dependencies(package-files pinkie-import)
endif()
set(PINKIE_LOCAL_ASSETS "" CACHE PATH "Optional private s1 data pack for local testing")
file(RELATIVE_PATH PINKIE_RELATIVE_ASSETS "${CMAKE_INSTALL_FULL_BINDIR}"
    "${CMAKE_INSTALL_FULL_DATADIR}/pinkie-reborn/assets/s1")
target_compile_definitions(pinkie-reborn PRIVATE PINKIE_VERSION="${PROJECT_VERSION}")
target_compile_definitions(pinkie_core PRIVATE
    PINKIE_DEFAULT_ASSETS="${PINKIE_LOCAL_ASSETS}"
    PINKIE_RELATIVE_ASSETS="${PINKIE_RELATIVE_ASSETS}"
    PINKIE_INSTALLED_ASSETS="${CMAKE_INSTALL_FULL_DATADIR}/pinkie-reborn/assets/s1")
option(PINKIE_INSTALL_ASSETS "Install locally extracted original game data" OFF)
if(PINKIE_INSTALL_ASSETS)
    if(NOT IS_DIRECTORY "${PINKIE_LOCAL_ASSETS}" OR NOT EXISTS "${PINKIE_LOCAL_ASSETS}/engine.bin")
        message(FATAL_ERROR "PINKIE_INSTALL_ASSETS requires an imported PINKIE_LOCAL_ASSETS s1 pack")
    endif()
    get_filename_component(PINKIE_LOCAL_ASSET_ROOT "${PINKIE_LOCAL_ASSETS}" DIRECTORY)
    install(DIRECTORY "${PINKIE_LOCAL_ASSET_ROOT}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/pinkie-reborn/assets"
        COMPONENT Game FILES_MATCHING PATTERN "*.bin" PATTERN "*.raw" PATTERN "*.MOD")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
