#include "server/domain/player/player.h"

#include <gtest/gtest.h>

using domain::player::Player;

TEST(PlayerInventoryTest, ImplementsTheContainerCapability)
{
	Player player{ core::PlayerId{ 1 }, "Player",
		       domain::world::MapPosition{} };
	domain::capabilities::IContainer &container = player;

	EXPECT_EQ(&container.get_inventory(), &player.get_inventory());
}

TEST(PlayerInventoryTest, StartsWithNineSlotsAndFirstSlotSelected)
{
	Player player{ core::PlayerId{ 1 }, "Player",
		       domain::world::MapPosition{} };

	EXPECT_EQ(player.get_inventory().capacity(),
		  domain::inventory::HOTBAR_SLOTS);
	EXPECT_EQ(player.get_inventory().capacity(), 9U);
	EXPECT_EQ(player.get_selected_slot(), 0U);
	EXPECT_EQ(player.get_selected_item(), nullptr);
}

TEST(PlayerInventoryTest, SelectsOnlySlotsBelongingToTheInventory)
{
	Player player{ core::PlayerId{ 1 }, "Player",
		       domain::world::MapPosition{} };

	EXPECT_TRUE(player.select_slot(0));
	EXPECT_TRUE(player.select_slot(domain::inventory::HOTBAR_SLOTS - 1));
	EXPECT_FALSE(player.select_slot(domain::inventory::HOTBAR_SLOTS));
	EXPECT_EQ(player.get_selected_slot(),
		  domain::inventory::HOTBAR_SLOTS - 1);
}

TEST(PlayerInventoryTest, ReturnsSelectedItemWhenSlotIsNotEmpty)
{
	Player player{ core::PlayerId{ 1 }, "Player",
		       domain::world::MapPosition{} };
	const core::ItemId hoe{ "hoe" };

	(void)player.get_inventory().add({ hoe, 1 }, 1);
	ASSERT_TRUE(player.select_slot(0));

	const auto *selected = player.get_selected_item();
	ASSERT_NE(selected, nullptr);
	EXPECT_EQ(selected->id, hoe);
	EXPECT_EQ(selected->quantity, 1);
}
