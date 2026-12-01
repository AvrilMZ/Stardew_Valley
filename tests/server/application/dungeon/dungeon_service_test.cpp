//
// Orquestación de los elementos de una mazmorra.
//

#include "server/application/dungeon/dungeon_service.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/mining/mining_service.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "../../../../server/domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::dungeon::DungeonChestService;
using application::dungeon::DungeonService;
using application::enemy::EnemyService;
using application::item::ItemRegistry;
using application::mining::MiningService;
using domain::config::GameConfig;
using domain::decoration::DungeonChest;
using domain::item::Item;
using domain::item::ItemCategory;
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
constexpr int MAP_SIZE = 24;
const core::ItemId COAL{ "coal" };

GameConfig make_config()
{
	GameConfig config;
	for (auto &[kind, enemy_stats] : config.enemies) {
		(void)kind;
		enemy_stats.spawn_weight = 0;
	}
	config.enemies.insert_or_assign("skeleton",
					GameConfig::EnemyStats{
						.health = 10,
						.damage = 1,
						.speed_multiplier = 1.0,
						.spawn_weight = 100,
						.min_group = 1,
						.max_group = 1,
						.min_cavern_level = 1,
					});
	config.skull.spawn_weight = 0;
	config.mining.spawn_density = 0.5;
	config.mining.max_nodes_per_zone = 4;
	config.mining.minerals.clear();
	config.mining.minerals.emplace("coal", GameConfig::MineralStats{
						       .spawn_weight = 100,
						       .hits = 1,
						       .min_cavern_level = 0,
					       });
	config.dungeon.chests.spawn_chance = 1.0;
	config.dungeon.chests.max_per_map = 1;
	config.dungeon.chests.gold_min = 30;
	config.dungeon.chests.gold_max = 30;
	return config;
}

Item make_item(std::string id, std::string name, const ItemCategory category)
{
	Item item;
	item.id = core::ItemId{ std::move(id) };
	item.name = std::move(name);
	item.category = category;
	return item;
}

ItemRegistry make_items()
{
	return ItemRegistry{ std::vector<Item>{
		make_item("coal", "Coal", ItemCategory::Material),
	} };
}

std::unique_ptr<Map> make_cavern()
{
	auto map = std::make_unique<Map>(CAVERN_ID, "Cavern", MAP_SIZE,
					 MAP_SIZE, MapType::Cavern, 1);
	for (int y = 0; y < MAP_SIZE; ++y) {
		for (int x = 0; x < MAP_SIZE; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

std::size_t count_minerals(const Map &map)
{
	std::size_t count = 0;
	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			if (map.mineral_at(math::Coordinate{ x, y }) !=
			    nullptr) {
				++count;
			}
		}
	}
	return count;
}

class DungeonFixture {
    public:
	explicit DungeonFixture(GameConfig config)
		: config(std::move(config))
		, world(4.0)
		, items(make_items())
		, mining(players, items, world, this->config)
		, enemies(players, world, this->config)
		, chests(players, world, enemies, this->config)
		, dungeon(mining, enemies, chests)
	{
		world.add_map(make_cavern());
		Map *cavern = world.find_map(CAVERN_ID);
		for (int y = 1; y < 9; ++y) {
			for (int x = 1; x < 9; ++x) {
				Tile tile = *cavern->tile_at({ x, y });
				tile.properties.mineral_zone = true;
				cavern->set_tile({ x, y }, tile);
			}
		}
		for (int y = 10; y < 18; ++y) {
			for (int x = 10; x < 18; ++x) {
				Tile tile = *cavern->tile_at({ x, y });
				tile.properties.spawn_zone = true;
				cavern->set_tile({ x, y }, tile);
			}
		}

		player = &players.add(PLAYER_ID, "Player");
		player->set_position(MapPosition{
			CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	}

	Map *map()
	{
		return world.find_map(CAVERN_ID);
	}

	GameConfig config;
	World world;
	tests::FakePlayerManager players;
	ItemRegistry items;
	MiningService mining;
	EnemyService enemies;
	DungeonChestService chests;
	DungeonService dungeon;
	Player *player{ nullptr };
};
} // namespace

// Comprueba que el spawn inicial genere minerales, enemigos y cofres.
TEST(DungeonServiceTest, SpawnInitialGeneratesAllElements)
{
	DungeonFixture fixture{ make_config() };

	fixture.dungeon.spawn_initial();

	EXPECT_GT(count_minerals(*fixture.map()), 0U);
	EXPECT_EQ(fixture.enemies.count(), 1U);
	ASSERT_EQ(fixture.chests.chests().size(), 1U);
	EXPECT_EQ(fixture.chests.chests().front().gold, 30);
	EXPECT_FALSE(fixture.chests.chests().front().opened);
}

// Comprueba que el nuevo día regenere todos los elementos de la mazmorra.
TEST(DungeonServiceTest, AdvanceDayRegeneratesAllElements)
{
	DungeonFixture fixture{ make_config() };
	fixture.dungeon.spawn_initial();
	ASSERT_EQ(fixture.chests.chests().size(), 1U);

	const DungeonChest chest = fixture.chests.chests().front();
	fixture.player->set_position(MapPosition{
		CAVERN_ID,
		chest.position.coordinate.y + 1 < MAP_SIZE ?
			math::Coordinate{ chest.position.coordinate.x,
					  chest.position.coordinate.y + 1 } :
			math::Coordinate{ chest.position.coordinate.x,
					  chest.position.coordinate.y - 1 } });
	ASSERT_TRUE(fixture.chests.open(PLAYER_ID, chest.id).opened);

	fixture.dungeon.advance_day();

	EXPECT_GT(count_minerals(*fixture.map()), 0U);
	EXPECT_EQ(fixture.enemies.count(), 1U);
	ASSERT_EQ(fixture.chests.chests().size(), 1U);
	EXPECT_FALSE(fixture.chests.chests().front().opened);
}
