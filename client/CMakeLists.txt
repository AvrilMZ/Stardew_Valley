# add_subdirectory(connection)
# add_subdirectory(lobby)

target_sources(sv_client
	PRIVATE
        src/main.cpp
        src/client.cpp

        src/model/world_state.cpp
        src/model/player_manager.cpp
        src/model/inventory.cpp

        src/view/world_view.cpp
        src/view/animation/animation.cpp
        src/view/SDL/texture_manager.cpp

        src/controller/game_controller.cpp
        src/controller/input/movement_controller.cpp
        src/controller/net/client_protocol.cpp
        src/controller/net/client_sender.cpp
        src/controller/net/client_receiver.cpp

        src/view/player_view.cpp
        src/view/map_view.cpp
        src/view/HUD/hotbar_view.cpp
        src/view/render/camera.cpp
        src/view/render/z_renderer.cpp

	PUBLIC
        src/client.h
        src/asset_paths.h

        src/model/world_state.h
        src/model/player_manager.h
        src/model/inventory.h

        src/view/world_view.h
        src/view/animation/animation.h
        src/view/SDL/window_config.h
        src/view/SDL/texture_manager.h
        src/view/sprite_layout.h

        src/controller/game_controller.h
        src/controller/input/movement_controller.h
        src/controller/net/client_protocol.h
        src/controller/net/client_sender.h
        src/controller/net/client_receiver.h

        src/view/player_view.h
        src/view/map_view.h
        src/view/HUD/hotbar_view.h
        src/view/render/camera.h
        src/view/render/z_renderer.h
)

target_link_libraries(sv_client
        # connection
        # lobby
        tomlplusplus::tomlplusplus)

target_compile_definitions(sv_client PRIVATE SV_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
if(SV_USER_MODE)
    target_compile_definitions(sv_client PRIVATE USER_MODE)
endif()
