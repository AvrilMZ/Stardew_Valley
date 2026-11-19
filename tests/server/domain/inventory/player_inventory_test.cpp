#include "server/domain/player/player.h"
#include "tests/server/support/test_character.h"

#include <gtest/gtest.h>

using domain::player::Player;

// Comprueba que el inventario del jugador implemente la interfaz común de contenedores.
TEST(PlayerInventoryTest, ImplementsTheContainerCapability)
{
	Player player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       domain::world::MapPosition{} };
	domain::capabilities::IContainer &container = player;

	EXPECT_EQ(&container.get_inventory(), &player.get_inventory());
}

// Comprueba que el inventario inicial tenga nueve espacios y seleccione el primero.
TEST(PlayerInventoryTest, StartsWithNineSlotsAndFirstSlotSelected)
{
	Player player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       domain::world::MapPosition{} };

	EXPECT_EQ(player.get_inventory().capacity(),
		  domain::inventory::HOTBAR_SLOTS);
	EXPECT_EQ(player.get_inventory().capacity(), 9U);
	EXPECT_EQ(player.get_selected_slot(), 0U);
	EXPECT_EQ(player.get_selected_item(), nullptr);
}

// Comprueba que solo se puedan seleccionar posiciones pertenecientes al inventario.
TEST(PlayerInventoryTest, SelectsOnlySlotsBelongingToTheInventory)
{
	Player player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       domain::world::MapPosition{} };

	EXPECT_TRUE(player.select_slot(0));
	EXPECT_TRUE(player.select_slot(domain::inventory::HOTBAR_SLOTS - 1));
	EXPECT_FALSE(player.select_slot(domain::inventory::HOTBAR_SLOTS));
	EXPECT_EQ(player.get_selected_slot(),
		  domain::inventory::HOTBAR_SLOTS - 1);
}

// Comprueba que la selección devuelva el artículo cuando el espacio no está vacío.
TEST(PlayerInventoryTest, ReturnsSelectedItemWhenSlotIsNotEmpty)
{
	Player player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       domain::world::MapPosition{} };
	const core::ItemId hoe{ "hoe" };

	(void)player.get_inventory().add({ hoe, 1 }, 1);
	ASSERT_TRUE(player.select_slot(0));

	const auto *selected = player.get_selected_item();
	ASSERT_NE(selected, nullptr);
	EXPECT_EQ(selected->id, hoe);
	EXPECT_EQ(selected->quantity, 1);
}
