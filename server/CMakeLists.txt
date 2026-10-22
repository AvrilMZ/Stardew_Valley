target_sources(sv_server
	PRIVATE
	main.cpp
	server.cpp
	infrastructure/game/game_loop.cpp
	infrastructure/network/acceptor.cpp
	infrastructure/network/clients_monitor.cpp
	infrastructure/network/server_protocol.cpp
	infrastructur/network/client_handler/client_handler.cpp
	infrastructur/network/client_handler/client_handler.cpp
	infrastructur/network/client_handler/server_sender.cpp
	infrastructur/network/client_handler/server_receiver.cpp

	PUBLIC
	server.h
	infrastructure/game/game_loop.h
	infrastructure/network/acceptor.h
	infrastructure/network/clients_monitor.h
	infrastructure/network/server_protocol.h
	infrastructur/network/client_handler/client_handler.h
	infrastructur/network/client_handler/client_handler.h
	infrastructur/network/client_handler/server_sender.h
	infrastructur/network/client_handler/server_receiver.h
)

target_link_libraries(sv_server tomlplusplus::tomlplusplus)

if(SV_USER_MODE)
	target_compile_definitions(sv_server PRIVATE USER_MODE)
endif()
