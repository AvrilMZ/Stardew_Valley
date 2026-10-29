#include "server/application/player/player_initializer.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "server/application/item/item_registry.h"

using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId PICKAXE{ "pickaxe" };
const core::ItemId WATERING_CAN{ "watering_can" };
const core::ItemId SHOVEL{ "shovel" };
const core::ItemId SWORD{ "sword" };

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

domain::player::Player make_player()
{
	return domain::player::Player{ core::PlayerId{ 1 }, "Player",
				       domain::world::MapPosition{} };
}
} // namespace

TEST(PlayerInitializerTest, AddsStartingTools)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	auto player = make_player();

	initializer.initialize(player);

	const auto &inventory = player.get_inventory();
	EXPECT_EQ(inventory.capacity(), domain::inventory::HOTBAR_SLOTS);
	EXPECT_EQ(inventory.count(PICKAXE), 1);
	EXPECT_EQ(inventory.count(WATERING_CAN), 1);
	EXPECT_EQ(inventory.count(SHOVEL), 1);
	EXPECT_EQ(inventory.count(SWORD), 1);

	EXPECT_EQ(inventory.at(0).id, PICKAXE);
	EXPECT_EQ(inventory.at(1).id, WATERING_CAN);
	EXPECT_EQ(inventory.at(2).id, SHOVEL);
	EXPECT_EQ(inventory.at(3).id, SWORD);

	std::size_t used_slots = 0;
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		if (!inventory.at(slot).empty()) {
			++used_slots;
		}
	}
	EXPECT_EQ(used_slots, 4U);
}

TEST(PlayerInitializerTest, ChoosesGoldInsideConfiguredRange)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, {}, 0, 100 };

	for (int i = 0; i < 100; ++i) {
		auto player = make_player();
		initializer.initialize(player);
		EXPECT_GE(player.get_gold(), 0);
		EXPECT_LE(player.get_gold(), 100);
	}
}

TEST(PlayerInitializerTest, SupportsFixedGoldRange)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, {}, 42, 42 };
	auto player = make_player();

	initializer.initialize(player);

	EXPECT_EQ(player.get_gold(), 42);
}

TEST(PlayerInitializerTest, RejectsUnknownStartingItems)
{
	const ItemRegistry registry = make_registry();

	EXPECT_THROW((PlayerInitializer{
			     registry, { core::ItemId{ "unknown" } }, 0, 100 }),
		     std::invalid_argument);
}

TEST(PlayerInitializerTest, RejectsInvalidGoldRanges)
{
	const ItemRegistry registry = make_registry();

	EXPECT_THROW((PlayerInitializer{ registry, {}, -1, 100 }),
		     std::invalid_argument);
	EXPECT_THROW((PlayerInitializer{ registry, {}, 10, 5 }),
		     std::invalid_argument);
}
