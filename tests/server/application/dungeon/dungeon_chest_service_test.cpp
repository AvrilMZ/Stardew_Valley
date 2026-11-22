//
// Cofres abandonados de las cavernas.
//

#include "server/application/dungeon/dungeon_chest_service.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "server/application/enemy/enemy_service.h"
#include "server/domain/config/game_config.h"
#include "server/domain/player/player.h"
#include "../../../../server/domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using domain::decoration::DungeonChest;
using domain::decoration::DungeonChestOpenResult;
using application::dungeon::DungeonChestService;
using application::enemy::EnemyService;
using domain::config::GameConfig;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId CAVERN_ID{ 10 };
const core::MapId FARM_ID{ 20 };
constexpr int MAP_SIZE = 20;

GameConfig make_config()
{
	GameConfig config;
	config.enemies.clear();
	config.skull.spawn_weight = 0;
	config.dungeon.chests.spawn_chance = 1.0;
	config.dungeon.chests.max_per_map = 1;
	config.dungeon.chests.gold_min = 50;
	config.dungeon.chests.gold_max = 50;
	config.dungeon.chests.interaction_radius = 2.0;
	return config;
}

std::unique_ptr<Map> make_map(const core::MapId id, const std::string &name,
			      const MapType type, const int level = 0)
{
	auto map = std::make_unique<Map>(id, name, MAP_SIZE, MAP_SIZE, type,
					 level);
	for (int y = 0; y < MAP_SIZE; ++y) {
		for (int x = 0; x < MAP_SIZE; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

math::Coordinate adjacent_to(const math::Coordinate &coordinate)
{
	if (coordinate.y + 1 < MAP_SIZE) {
		return math::Coordinate{ coordinate.x, coordinate.y + 1 };
	}
	return math::Coordinate{ coordinate.x, coordinate.y - 1 };
}

class ChestFixture {
    public:
	explicit ChestFixture(GameConfig config)
		: config(std::move(config))
		, world(4.0)
		, enemies(players, world, &this->config)
		, chests(players, world, enemies, &this->config)
	{
		world.add_map(
			make_map(CAVERN_ID, "Cavern", MapType::Cavern, 1));
		player = &players.add(PLAYER_ID,
				      tests::make_character("Player"));
		player->set_position(
			MapPosition{ CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	}

	Map *map()
	{
		return world.find_map(CAVERN_ID);
	}

	const DungeonChest *first_chest()
	{
		return chests.chests().empty() ? nullptr :
						 &chests.chests().front();
	}

	GameConfig config;
	World world;
	tests::FakePlayerManager players;
	EnemyService enemies;
	DungeonChestService chests;
	Player *player{ nullptr };
};
} // namespace

// Comprueba que los cofres abandonados sólo aparezcan en cavernas.
TEST(DungeonChestServiceTest, SpawnsOnlyInCaverns)
{
	ChestFixture fixture{ make_config() };
	fixture.world.add_map(make_map(FARM_ID, "Farm", MapType::Farm));

	fixture.chests.spawn_chests();

	const std::vector<DungeonChest> &chests = fixture.chests.chests();
	ASSERT_EQ(chests.size(), 1U);
	EXPECT_EQ(chests.front().position.map_id, CAVERN_ID);
	EXPECT_EQ(chests.front().gold, 50);
	EXPECT_FALSE(chests.front().opened);
	EXPECT_TRUE(fixture.map()->is_walkable(
		chests.front().position.coordinate));
	EXPECT_NE(fixture.chests.find_at(
			  chests.front().position.map_id,
			  chests.front().position.coordinate),
		  nullptr);
}

// Comprueba que el cofre no se genere sobre el jugador.
TEST(DungeonChestServiceTest, AvoidsPlayerPosition)
{
	ChestFixture fixture{ make_config() };

	fixture.chests.spawn_chests();

	ASSERT_EQ(fixture.chests.chests().size(), 1U);
	EXPECT_NE(fixture.chests.chests().front().position.coordinate,
		  fixture.player->get_position().coordinate);
}

// Comprueba que abrir un cofre entregue su oro una sola vez.
TEST(DungeonChestServiceTest, OpeningChestAwardsGoldOnce)
{
	ChestFixture fixture{ make_config() };
	fixture.chests.spawn_chests();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	fixture.player->set_position(MapPosition{
		CAVERN_ID, adjacent_to(chest.position.coordinate) });
	fixture.player->set_gold(0);

	const DungeonChestOpenResult first =
		fixture.chests.open(PLAYER_ID, chest.id);

	EXPECT_TRUE(first.handled);
	EXPECT_TRUE(first.opened);
	EXPECT_EQ(first.gold, 50);
	EXPECT_EQ(fixture.player->get_gold(), 50);

	const DungeonChestOpenResult second =
		fixture.chests.open(PLAYER_ID, chest.id);

	EXPECT_TRUE(second.handled);
	EXPECT_FALSE(second.opened);
	EXPECT_EQ(second.gold, 0);
	EXPECT_EQ(fixture.player->get_gold(), 50);
}

// Comprueba que no se pueda abrir un cofre desde lejos.
TEST(DungeonChestServiceTest, CannotOpenChestFromFarAway)
{
	GameConfig config = make_config();
	config.dungeon.chests.interaction_radius = 0.5;
	ChestFixture fixture{ config };
	fixture.chests.spawn_chests();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	fixture.player->set_position(MapPosition{
		CAVERN_ID, adjacent_to(chest.position.coordinate) });
	fixture.player->set_gold(0);

	const DungeonChestOpenResult result =
		fixture.chests.open(PLAYER_ID, chest.id);

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.opened);
	EXPECT_EQ(result.gold, 0);
	EXPECT_EQ(fixture.player->get_gold(), 0);
	EXPECT_FALSE(fixture.chests.chests().front().opened);
}

// Comprueba que un cofre sin oro se abra sin entregar recompensa.
TEST(DungeonChestServiceTest, OpeningEmptyChestGivesNoGold)
{
	GameConfig config = make_config();
	config.dungeon.chests.gold_min = 0;
	config.dungeon.chests.gold_max = 0;
	ChestFixture fixture{ config };
	fixture.chests.spawn_chests();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	ASSERT_EQ(chest.gold, 0);
	fixture.player->set_position(MapPosition{
		CAVERN_ID, adjacent_to(chest.position.coordinate) });
	fixture.player->set_gold(0);

	const DungeonChestOpenResult result =
		fixture.chests.open(PLAYER_ID, chest.id);

	EXPECT_TRUE(result.opened);
	EXPECT_EQ(result.gold, 0);
	EXPECT_EQ(fixture.player->get_gold(), 0);
}

// Comprueba que la interacción abra el cofre al clicar su coordenada, sin
// importar el objeto seleccionado.
TEST(DungeonChestServiceTest, OpensChestAtClickedCoordinate)
{
	ChestFixture fixture{ make_config() };
	fixture.chests.spawn_chests();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	fixture.player->set_position(MapPosition{
		CAVERN_ID, adjacent_to(chest.position.coordinate) });

	const DungeonChestOpenResult result =
		fixture.chests.open_at(PLAYER_ID, chest.position.coordinate);

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.opened);
	EXPECT_EQ(result.gold, 50);
}

// Comprueba que un clic sin cofre no sea reclamado por este servicio.
TEST(DungeonChestServiceTest, IgnoresClicksWithoutAChest)
{
	ChestFixture fixture{ make_config() };
	fixture.chests.spawn_chests();

	const DungeonChestOpenResult result = fixture.chests.open_at(
		PLAYER_ID, math::Coordinate{ 1, 1 });

	EXPECT_FALSE(result.handled);
	EXPECT_FALSE(result.opened);
}

// Comprueba que el nuevo día regenere los cofres.
TEST(DungeonChestServiceTest, AdvanceDayRegeneratesChests)
{
	ChestFixture fixture{ make_config() };
	fixture.chests.spawn_chests();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	fixture.player->set_position(MapPosition{
		CAVERN_ID, adjacent_to(chest.position.coordinate) });
	ASSERT_TRUE(fixture.chests.open(PLAYER_ID, chest.id).opened);

	fixture.chests.advance_day();

	ASSERT_EQ(fixture.chests.chests().size(), 1U);
	EXPECT_FALSE(fixture.chests.chests().front().opened);
	EXPECT_EQ(fixture.chests.chests().front().gold, 50);
}
