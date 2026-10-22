target_sources(sv_server
	PRIVATE
	main.cpp
	server_protocol.cpp
	
	PUBLIC
	server_protocol.h
)

if(SV_USER_MODE)
	target_compile_definitions(sv_server PRIVATE USER_MODE)
endif()
