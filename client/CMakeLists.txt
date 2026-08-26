add_subdirectory(connection)
add_subdirectory(lobby)

target_sources(sv_client
	PRIVATE
        main.cpp

	PUBLIC
)

target_link_libraries(sv_client connection lobby tomlplusplus::tomlplusplus)

if(SV_USER_MODE)
    target_compile_definitions(sv_client PRIVATE USER_MODE)
endif()
