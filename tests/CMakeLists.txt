file(GLOB_RECURSE CPP_SRC CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

target_sources(sv_tests
	PRIVATE ${CPP_SRC}
		${CMAKE_SOURCE_DIR}/server/application/command/start_movement_cmd.cpp
		${CMAKE_SOURCE_DIR}/server/application/command/stop_movement_cmd.cpp
		${CMAKE_SOURCE_DIR}/server/application/command/select_slot_cmd.cpp
		${CMAKE_SOURCE_DIR}/server/application/command/move_item_cmd.cpp
		${CMAKE_SOURCE_DIR}/server/application/command/use_item_cmd.cpp
		${CMAKE_SOURCE_DIR}/server/application/community/community_center_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/farming/crop_registry.cpp
		${CMAKE_SOURCE_DIR}/server/application/farming/farm_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/day/day_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/dungeon/dungeon_chest_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/dungeon/dungeon_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/combat_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/behaviors/orc_behavior.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/behaviors/skeleton_behavior.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/behaviors/skull_behavior.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/behaviors/stats_enemy_behavior.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/behaviors/vampire_behavior.cpp
		${CMAKE_SOURCE_DIR}/server/application/enemy/enemy_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/inventory/inventory_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/item/item_registry.cpp
		${CMAKE_SOURCE_DIR}/server/application/market/market_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/mining/mining_service.cpp
		${CMAKE_SOURCE_DIR}/server/application/player/player_initializer.cpp
		${CMAKE_SOURCE_DIR}/server/application/player/player_manager.cpp
		${CMAKE_SOURCE_DIR}/server/application/time/time_service.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/bed.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/chest.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/placeable.cpp
		${CMAKE_SOURCE_DIR}/server/domain/decoration/placeable_registry.cpp
		${CMAKE_SOURCE_DIR}/server/domain/community/community_center.cpp
		${CMAKE_SOURCE_DIR}/server/domain/enemy/enemy.cpp
		${CMAKE_SOURCE_DIR}/server/domain/farming/crop.cpp
		${CMAKE_SOURCE_DIR}/server/domain/farming/quality_utils.cpp
		${CMAKE_SOURCE_DIR}/server/domain/inventory/inventory.cpp
		${CMAKE_SOURCE_DIR}/server/domain/inventory/inventory_slot.cpp
		${CMAKE_SOURCE_DIR}/server/domain/market/vendor.cpp
		${CMAKE_SOURCE_DIR}/server/domain/player/player.cpp
		${CMAKE_SOURCE_DIR}/server/domain/time/game_clock.cpp
		${CMAKE_SOURCE_DIR}/server/domain/world/map.cpp
		${CMAKE_SOURCE_DIR}/server/domain/world/world.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handler.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handlers/day_handlers.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handlers/inventory_handlers.cpp
		${CMAKE_SOURCE_DIR}/server/infrastructure/game/command_handlers/movement_handlers.cpp
)

target_compile_definitions(sv_tests PRIVATE
	SV_TEST_CONFIG_FILE="${CMAKE_SOURCE_DIR}/server/config/game.toml"
	SV_TEST_GAME_DATA_FILE="${CMAKE_SOURCE_DIR}/server/data/game_data.toml"
	SV_TEST_WORLD_FILE="${CMAKE_SOURCE_DIR}/maps/mundo_1_jugadores.toml"
)
