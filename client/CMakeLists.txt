# add_subdirectory(connection)
# add_subdirectory(lobby)

target_sources(sv_client
	PRIVATE
        src/main.cpp
        src/client.cpp

        src/view/world_view.cpp
        
	PUBLIC
        src/client.h

        src/view/world_view.h
        src/view/SDL/window_config.h
)

target_link_libraries(sv_client
        # connection
        # lobby
        tomlplusplus::tomlplusplus)

if(SV_USER_MODE)
    target_compile_definitions(sv_client PRIVATE USER_MODE)
endif()
