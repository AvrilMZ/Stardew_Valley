# add_subdirectory(connection)
# add_subdirectory(lobby)

target_sources(sv_client
	PRIVATE
        src/main.cpp
        src/client.cpp

        src/view/world_view.cpp
        
        src/view/animation/animation.cpp

        src/view/SDL/texture_manager.cpp

	PUBLIC
        src/client.h
        src/asset_paths.h

        src/view/world_view.h

        src/view/animation/animation.cpp

        src/view/SDL/window_config.h

        src/view/SDL/texture_manager.h
        src/view/sprite_layout.h
)

target_link_libraries(sv_client
        # connection
        # lobby
        tomlplusplus::tomlplusplus)

target_compile_definitions(sv_client PRIVATE SV_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
if(SV_USER_MODE)
    target_compile_definitions(sv_client PRIVATE USER_MODE)
endif()

