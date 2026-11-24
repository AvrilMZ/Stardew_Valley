#include "server/application/player/player_manager.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/domain/decoration/bed.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"

using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId PICKAXE{ "pickaxe" };
const core::ItemId WATERING_CAN{ "watering_can" };
const core::ItemId SHOVEL{ "shovel" };
const core::ItemId SWORD{ "sword" };
const core::ItemId BED{ "bed" };

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		{ PICKAXE, "Pickaxe", ItemCategory::Tool, 1, false, false,
		  false, false },
		{ WATERING_CAN, "Watering Can", ItemCategory::Tool, 1, false,
		  false, false, false },
		{ SHOVEL, "Shovel", ItemCategory::Tool, 1, false, false, false,
		  false },
		{ SWORD, "Sword", ItemCategory::Tool, 1, false, false, false,
		  false },
		{ BED, "Bed", ItemCategory::Decoration, 1, false, false, false,
		  false },
	} };
}

std::vector<core::ItemId> make_starting_items()
{
	return { PICKAXE, WATERING_CAN, SHOVEL, SWORD };
}

std::unique_ptr<domain::world::Map> make_farm()
{
	auto map = std::make_unique<domain::world::Map>(core::MapId{ 0 },
							"Farm", 5, 5);
	for (int y = 0; y < 5; ++y) {
		for (int x = 0; x < 5; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}
} // namespace

// Comprueba que un jugador nuevo aparezca en la granja y reciba su estado inicial.
TEST(PlayerManagerTest, SpawnsNewPlayerOnFarmWithStartingState)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));

	const auto *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_EQ(farm->get_name(), "Farm");
	EXPECT_EQ(player.get_position().map_id, farm->get_id());
	EXPECT_EQ(player.get_position().coordinate.x, 2);
	EXPECT_EQ(player.get_position().coordinate.y, 2);

	EXPECT_EQ(player.get_inventory().count(PICKAXE), 1);
	EXPECT_EQ(player.get_inventory().count(WATERING_CAN), 1);
	EXPECT_EQ(player.get_inventory().count(SHOVEL), 1);
	EXPECT_EQ(player.get_inventory().count(SWORD), 1);
	EXPECT_GE(player.get_gold(), 0);
	EXPECT_LE(player.get_gold(), 100);

	EXPECT_EQ(farm->placeable_count(), 0U);
	EXPECT_EQ(farm->find_bed(player.get_id()), nullptr);
	EXPECT_FALSE(farm->get_spawn_position(player.get_id()).has_value());
}

// Comprueba que volver a registrar al mismo jugador conserve su estado existente.
TEST(PlayerManagerTest, DoesNotReinitializeExistingPlayer)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	const auto gold = player.get_gold();
	const auto *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	ASSERT_EQ(farm->placeable_count(), 0U);
	EXPECT_EQ(farm->find_bed(player.get_id()), nullptr);

	auto &same_player = players.add(core::PlayerId{ 1 },
					tests::make_character("Other )Name"));

	EXPECT_EQ(&same_player, &player);
	EXPECT_EQ(same_player.get_gold(), gold);
	EXPECT_EQ(same_player.get_inventory().count(PICKAXE), 1);
	EXPECT_EQ(farm->placeable_count(), 0U);
	EXPECT_EQ(farm->find_bed(player.get_id()), nullptr);
}

// Comprueba que un jugador que regresa use el punto de aparición.
TEST(PlayerManagerTest, KeepsPlayerStateAfterRejoin)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	const core::PlayerId player_id{ 1 };
	auto &original =
		players.add(player_id, tests::make_character("Player"));
	const auto gold = original.get_gold();
	const auto position = original.get_position();

	players.remove(player_id);

	// Desconectado: no está entre los jugadores en juego
	EXPECT_EQ(players.find(player_id), nullptr);
	EXPECT_TRUE(players.all().empty());

	auto &player = players.add(player_id, tests::make_character("Player"));

	// Es el mismo jugador, con el mismo estado
	EXPECT_EQ(&player, &original);
	EXPECT_EQ(player.get_gold(), gold);
	EXPECT_EQ(player.get_position().map_id, position.map_id);
	EXPECT_EQ(player.get_position().coordinate.x, position.coordinate.x);
	EXPECT_EQ(player.get_position().coordinate.y, position.coordinate.y);
	EXPECT_EQ(player.get_inventory().count(PICKAXE), 1);
}

// Comprueba que el alta falle si ningún mapa ofrece una posición de aparición válida.
TEST(PlayerManagerTest, FailsWhenThereIsNoSpawn)
{
	domain::world::World world{ 4.0 };
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	EXPECT_THROW((void)players.add(core::PlayerId{ 1 },
				       tests::make_character("Player")),
		     std::runtime_error);
}
