//
// Trampas de las mazmorras.
//

#include "server/application/dungeon/trap_service.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "server/domain/config/game_config.h"
#include "../../../../server/domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::dungeon::TrapService;
using application::dungeon::TrapType;
using domain::config::GameConfig;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId CAVERN_ID{ 10 };
constexpr int MAP_SIZE = 12;

GameConfig make_config()
{
	GameConfig config;
	config.traps.clear();
	config.traps.emplace("spikes", GameConfig::TrapStats{
					       .damage = 8,
					       .activation_ms = 100,
					       .cooldown_ms = 50,
					       .spawn_chance = 1.0,
				       });
	config.traps.emplace("flamethrower", GameConfig::TrapStats{
						     .damage = 12,
						     .activation_ms = 100,
						     .cooldown_ms = 50,
						     .spawn_chance = 1.0,
					     });
	return config;
}

std::unique_ptr<Map> make_cavern()
{
	return tests::walkable_map(CAVERN_ID, "Cavern", MAP_SIZE, MAP_SIZE,
				   MapType::Cavern, 1);
}

void mark_spawn_tile(Map &map, const math::Coordinate &coordinate)
{
	Tile tile = *map.tile_at(coordinate);
	tile.properties.spawn_zone = true;
	map.set_tile(coordinate, tile);
}
} // namespace

// Comprueba que aparezcan trampas de suelo en las casillas marcadas como zona de spawn.
TEST(TrapServiceTest, SpawnCreatesFloorTrapsInSpawnZones)
{
	GameConfig config = make_config();
	World world{ 4.0 };
	world.add_map(make_cavern());

	Map *map = world.find_map(CAVERN_ID);
	ASSERT_NE(map, nullptr);
	mark_spawn_tile(*map, { 2, 2 });

	tests::FakePlayerManager players;
	TrapService service{ players, world, config };
	service.spawn_traps();

	EXPECT_GT(service.count(), 0U);
	const auto *trap = service.find_at(CAVERN_ID, { 2, 2 });
	ASSERT_NE(trap, nullptr);
	EXPECT_EQ(trap->type, TrapType::FloorSpikes);
	EXPECT_EQ(trap->damage, 8);
	EXPECT_DOUBLE_EQ(trap->activation_seconds, 0.1);
	EXPECT_DOUBLE_EQ(trap->cooldown_seconds, 0.05);
}

// Comprueba que una trampa solo dañe una vez transcurrido su tiempo de activación.
TEST(TrapServiceTest, AppliesDamageAfterActivationTime)
{
	GameConfig config = make_config();
	World world{ 4.0 };
	world.add_map(make_cavern());

	Map *map = world.find_map(CAVERN_ID);
	ASSERT_NE(map, nullptr);
	mark_spawn_tile(*map, { 2, 2 });

	tests::FakePlayerManager players;
	auto *player = &players.add(PLAYER_ID, "Player");
	player->set_position(MapPosition{ CAVERN_ID, { 2, 2 } });

	TrapService service{ players, world, config };
	service.spawn_traps();

	const int initial_health = player->get_health();
	service.update(std::chrono::duration<double>{ 0.05 });
	EXPECT_EQ(player->get_health(), initial_health);

	service.update(std::chrono::duration<double>{ 0.06 });
	EXPECT_EQ(player->get_health(), initial_health - 8);
}

// Comprueba que un lanzallamas en la pared dañe a los jugadores de la casilla vecina.
TEST(TrapServiceTest, WallTrapsDamageAdjacentPlayers)
{
	GameConfig config = make_config();
	World world{ 4.0 };
	world.add_map(make_cavern());

	Map *map = world.find_map(CAVERN_ID);
	ASSERT_NE(map, nullptr);

	// Pared adyacente a la zona de spawn.
	map->add_element(MapElement{
		.type = MapElementType::Wall,
		.position = { 1, 2 },
	});

	tests::FakePlayerManager players;
	auto *player = &players.add(PLAYER_ID, "Player");
	player->set_position(MapPosition{ CAVERN_ID, { 2, 2 } });

	TrapService service{ players, world, config };
	service.spawn_traps();

	const auto *trap = service.find_at(CAVERN_ID, { 1, 2 });
	ASSERT_NE(trap, nullptr);
	EXPECT_EQ(trap->type, TrapType::WallFlamethrower);

	const int initial_health = player->get_health();
	service.update(std::chrono::duration<double>{ 0.05 });
	EXPECT_EQ(player->get_health(), initial_health);

	service.update(std::chrono::duration<double>{ 0.06 });
	EXPECT_EQ(player->get_health(), initial_health - 12);
}

// Comprueba que la generación falle si la configuración no declare estadísticas de trampas.
TEST(TrapServiceTest, RequiresTrapStatsInsteadOfUsingHardcodedDefaults)
{
	GameConfig config;
	World world{ 4.0 };
	world.add_map(make_cavern());

	Map *map = world.find_map(CAVERN_ID);
	ASSERT_NE(map, nullptr);
	mark_spawn_tile(*map, { 2, 2 });

	tests::FakePlayerManager players;
	TrapService service{ players, world, config };
	EXPECT_THROW(service.spawn_traps(), std::out_of_range);
}