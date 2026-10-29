#include "server/application/player/player_manager.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/domain/world/map.h"
#include "server/domain/world/tile.h"
#include "server/domain/world/world.h"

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

TEST(PlayerManagerTest, SpawnsNewPlayerOnFarmWithStartingState)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	auto &player = players.add(core::PlayerId{ 1 }, "Player");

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
	EXPECT_EQ(player.get_inventory().count(BED), 0);
	EXPECT_GE(player.get_gold(), 0);
	EXPECT_LE(player.get_gold(), 100);

	const auto *bed = farm->find_bed(player.get_id());
	ASSERT_NE(bed, nullptr);
	EXPECT_EQ(bed->get_type(), BED);
	EXPECT_EQ(bed->get_owner(), player.get_id());
	EXPECT_EQ(bed->get_position().map_id, farm->get_id());
	EXPECT_EQ(bed->get_position().coordinate.x, 2);
	EXPECT_EQ(bed->get_position().coordinate.y, 2);

	const auto spawn = farm->get_spawn_position(player.get_id());
	ASSERT_TRUE(spawn.has_value());
	EXPECT_EQ(spawn->x, 2);
	EXPECT_EQ(spawn->y, 2);
}

TEST(PlayerManagerTest, DoesNotReinitializeExistingPlayer)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	const auto gold = player.get_gold();
	const auto *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	ASSERT_EQ(farm->placeable_count(), 1U);
	const auto bed_id = farm->find_bed(player.get_id())->get_id();

	auto &same_player = players.add(core::PlayerId{ 1 }, "Other Name");

	EXPECT_EQ(&same_player, &player);
	EXPECT_EQ(same_player.get_gold(), gold);
	EXPECT_EQ(same_player.get_inventory().count(PICKAXE), 1);
	EXPECT_EQ(same_player.get_inventory().count(BED), 0);
	EXPECT_EQ(farm->placeable_count(), 1U);
	ASSERT_NE(farm->find_bed(player.get_id()), nullptr);
	EXPECT_EQ(farm->find_bed(player.get_id())->get_id(), bed_id);
}

TEST(PlayerManagerTest, ReusesBedWhenPlayerRejoins)
{
	domain::world::World world{ 4.0 };
	world.add_map(make_farm());
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	(void)players.add(core::PlayerId{ 1 }, "Player");
	const auto *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	ASSERT_EQ(farm->placeable_count(), 1U);

	players.remove(core::PlayerId{ 1 });
	auto &player = players.add(core::PlayerId{ 1 }, "Player");

	EXPECT_EQ(farm->placeable_count(), 1U);
	EXPECT_EQ(player.get_inventory().count(PICKAXE), 1);
	EXPECT_EQ(player.get_inventory().count(BED), 0);
	ASSERT_NE(farm->find_bed(player.get_id()), nullptr);
}

TEST(PlayerManagerTest, FailsWhenThereIsNoSpawn)
{
	domain::world::World world{ 4.0 };
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	PlayerManager players{ world, initializer };

	EXPECT_THROW((void)players.add(core::PlayerId{ 1 }, "Player"),
		     std::runtime_error);
}
