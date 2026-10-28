file(GLOB CPP_SRC
	"*.cpp"
)

target_sources(sv_tests
	PRIVATE ${CPP_SRC}
		${CMAKE_SOURCE_DIR}/server/application/command/start_movement_command.cpp
		${CMAKE_SOURCE_DIR}/server/application/command/stop_movement_command.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/bed.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/placeable.cpp
		${CMAKE_SOURCE_DIR}/server/domain/player/player.cpp
		${CMAKE_SOURCE_DIR}/server/domain/world/map.cpp
		${CMAKE_SOURCE_DIR}/server/domain/world/world.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handler.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handlers/movement_handlers.cpp
)

target_compile_definitions(sv_tests PRIVATE
	SV_TEST_CONFIG_FILE="${CMAKE_SOURCE_DIR}/server/config/game.toml"
)
