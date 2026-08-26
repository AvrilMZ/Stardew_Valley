target_sources(sv_server
	PRIVATE
	main.cpp
	
	PUBLIC
)

target_link_libraries(sv_server tomlplusplus::tomlplusplus)

if(SV_USER_MODE)
	target_compile_definitions(sv_server PRIVATE USER_MODE)
endif()
