cmake_minimum_required(VERSION 3.24)

# CPU profiling
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0")

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif ()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif ()

set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(stardew_valley
        VERSION 1.0
        HOMEPAGE_URL "https://github.com/AvrilMZ/Stardew_Valley"
        LANGUAGES CXX
)

option(SV_TESTS "Enable / disable tests." ON)
option(SV_CLIENT "Enable / disable client program." ON)
option(SV_SERVER "Enable / disable server program." ON)
option(SV_EDITOR "Enable / disable editor program." OFF)
option(SV_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." ON)
option(SV_USER_MODE "" OFF)

# Rutas compiladas en los ejecutables instalados.
set(SV_ASSETS_INSTALL_DIR "" CACHE PATH "Installed assets directory")
set(SV_SERVER_CONFIG_PATH "" CACHE STRING "Installed game.toml path")
set(SV_SERVER_DATA_PATH "" CACHE STRING "Installed game_data.toml path")

# Cliente y editor comparten la misma carpeta de assets y la misma resolución
# de rutas (common/asset_paths.h).
function(sv_set_assets_dir target)
    if (SV_USER_MODE)
        target_compile_definitions(${target} PRIVATE USER_MODE)
    elseif (SV_ASSETS_INSTALL_DIR)
        target_compile_definitions(${target} PRIVATE SV_ASSETS_DIR="${SV_ASSETS_INSTALL_DIR}")
    else ()
        target_compile_definitions(${target} PRIVATE SV_ASSETS_DIR="${CMAKE_SOURCE_DIR}/client/assets")
    endif ()
endfunction()

message(CMAKE_CXX_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}")

# Common lib
add_library(sv_common STATIC)

add_subdirectory(common/)

include(cmake/CompilerWarnings.cmake)
set_project_warnings(sv_common ${SV_MAKE_WARNINGS_AS_ERRORS} FALSE)

target_include_directories(sv_common PUBLIC .)

# SDL2 / SDL2pp
if (SV_CLIENT)
    include(FetchContent)

    FetchContent_Declare(
            SDL2
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-2.30.8
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
            OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
            SDL2_image
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
            GIT_TAG release-2.8.2
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
            OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
            SDL2_mixer
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
            GIT_TAG release-2.8.0
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
            OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
            SDL2_ttf
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
            GIT_TAG release-2.22.0
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
            OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
            libSDL2pp
            OVERRIDE_FIND_PACKAGE
            URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    set(SDL2PP_WITH_IMAGE ON)
    set(SDL2PP_WITH_MIXER ON)
    set(SDL2PP_WITH_TTF ON)

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)

    set_target_properties(SDL2_image SDL2_mixer SDL2_ttf SDL2pp PROPERTIES
            INSTALL_RPATH "$ORIGIN"
            BUILD_WITH_INSTALL_RPATH FALSE
    )
endif ()

# Qt
if (SV_CLIENT OR SV_EDITOR)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Multimedia MultimediaWidgets Concurrent REQUIRED)
    find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Multimedia MultimediaWidgets Concurrent REQUIRED)
endif ()

# tomlplusplus
if (SV_EDITOR OR SV_CLIENT OR SV_SERVER OR SV_TESTS)
    include(FetchContent)

    FetchContent_Declare(
            tomlplusplus
            GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
            GIT_TAG v3.4.0
            GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(tomlplusplus)
endif ()

# Configuración y contenido del juego (modelos de dominio + loaders TOML)
if (SV_SERVER OR SV_TESTS)
    add_library(sv_config STATIC)

    target_sources(sv_config
            PRIVATE
            server/infrastructure/config/config_loader.cpp
            server/infrastructure/config/game_data_loader.cpp
            server/infrastructure/config/world_loader.cpp
            server/infrastructure/config/world_list_loader.cpp

            PUBLIC
            server/domain/config/game_config.h
            server/domain/config/game_data.h
            server/domain/market/vendor.h
            server/infrastructure/config/config_loader.h
            server/infrastructure/config/game_data_loader.h
            server/infrastructure/config/world_loader.h
            server/infrastructure/config/world_entry.h
            server/infrastructure/config/world_list_loader.h
            server/infrastructure/config/toml_utils.h
    )

    target_include_directories(sv_config PUBLIC .)
    target_link_libraries(sv_config PUBLIC tomlplusplus::tomlplusplus)

    set_project_warnings(sv_config ${SV_MAKE_WARNINGS_AS_ERRORS} FALSE)
endif ()

# Client
if (SV_CLIENT)
    add_executable(sv_client)

    add_dependencies(sv_client sv_common)

    add_subdirectory(client)

    set_project_warnings(sv_client ${SV_MAKE_WARNINGS_AS_ERRORS} FALSE)

    target_include_directories(sv_client PRIVATE ${libSDL2pp_SOURCE_DIR})

    target_link_libraries(sv_client
            sv_common
            SDL2pp::SDL2pp
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Multimedia
            Qt${QT_VERSION_MAJOR}::MultimediaWidgets
            Qt${QT_VERSION_MAJOR}::Concurrent
    )

    sv_set_assets_dir(sv_client)

    set_target_properties(sv_client PROPERTIES
            INSTALL_RPATH "$ORIGIN/../lib/stardew_valley"
            BUILD_WITH_INSTALL_RPATH FALSE
    )
endif ()

# Server
if (SV_SERVER)
    add_executable(sv_server)

    add_dependencies(sv_server sv_common)

    add_subdirectory(server)

    set_project_warnings(sv_server ${SV_MAKE_WARNINGS_AS_ERRORS} FALSE)

    target_link_libraries(sv_server
            sv_common
            sv_config
    )

    if (SV_SERVER_CONFIG_PATH)
        target_compile_definitions(sv_server PRIVATE
                SV_SERVER_CONFIG_PATH="${SV_SERVER_CONFIG_PATH}"
                SV_SERVER_DATA_PATH="${SV_SERVER_DATA_PATH}"
        )
    endif ()
endif ()

# Editor
if (SV_EDITOR)
    add_executable(sv_editor)

    add_dependencies(sv_editor sv_common)

    add_subdirectory(editor)

    set_project_warnings(sv_editor ${SV_MAKE_WARNINGS_AS_ERRORS} FALSE)

    target_link_libraries(sv_editor
            sv_common
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Multimedia
            Qt${QT_VERSION_MAJOR}::MultimediaWidgets
    )

    sv_set_assets_dir(sv_editor)
endif ()

# Tests
if (SV_TESTS)
    include(FetchContent)

    FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    add_executable(sv_tests)

    enable_testing()

    add_dependencies(sv_tests sv_common)

    target_include_directories(sv_tests PUBLIC .)

    add_subdirectory(tests/)

    gtest_discover_tests(sv_tests)

    set_project_warnings(sv_tests ${SV_MAKE_WARNINGS_AS_ERRORS} TRUE)

    target_sources(sv_tests
            PRIVATE
            ${CMAKE_SOURCE_DIR}/server/infrastructure/network/server_protocol.cpp
            ${CMAKE_SOURCE_DIR}/client/src/net/client_protocol.cpp
    )

    target_include_directories(sv_tests
            PUBLIC
            ${gtest_SOURCE_DIR}/include
            ${gmock_SOURCE_DIR}/include
    )

    target_link_libraries(sv_tests
            sv_common
            sv_config
            GTest::gtest
    )
endif ()

# Instalación
if (SV_CLIENT)
    install(TARGETS sv_client RUNTIME DESTINATION bin)

    install(TARGETS SDL2 SDL2_image SDL2_mixer SDL2_ttf SDL2pp
            LIBRARY DESTINATION lib/stardew_valley
            RUNTIME DESTINATION lib/stardew_valley
    )
endif ()

if (SV_SERVER)
    install(TARGETS sv_server RUNTIME DESTINATION bin)
    install(FILES
            ${CMAKE_SOURCE_DIR}/server/config/game.toml
            ${CMAKE_SOURCE_DIR}/server/data/game_data.toml
            DESTINATION $ENV{HOME}/.config/stardew_valley)
endif ()

if (SV_EDITOR)
    install(TARGETS sv_editor RUNTIME DESTINATION bin)
endif ()

if (SV_CLIENT OR SV_EDITOR)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/client/assets/ DESTINATION share/stardew_valley/assets)
endif ()

if (SV_CLIENT OR SV_SERVER)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/maps/ DESTINATION share/stardew_valley/maps)
endif ()
