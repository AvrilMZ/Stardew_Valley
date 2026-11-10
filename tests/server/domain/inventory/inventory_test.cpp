#include "server/domain/inventory/inventory.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

using domain::inventory::Inventory;
using domain::inventory::InventorySlot;
using domain::item::ItemStack;
using Quality = ::Quality;

namespace
{
const core::ItemId ITEM_A{ "item_a" };
const core::ItemId ITEM_B{ "item_b" };
} // namespace

// Comprueba que los artículos se apilen y ocupen espacios adicionales al superar el máximo.
TEST(InventoryTest, AddsItemsStackingAndSpillingIntoNewSlots)
{
	Inventory inventory{ 2 };

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 15 }, 10), 0);
	EXPECT_EQ(inventory.at(0).quantity, 10);
	EXPECT_EQ(inventory.at(1).quantity, 5);
	EXPECT_EQ(inventory.count(ITEM_A), 15);

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 10 }, 10), 5);
	EXPECT_EQ(inventory.at(0).quantity, 10);
	EXPECT_EQ(inventory.at(1).quantity, 10);
	EXPECT_TRUE(inventory.is_full());
}

// Comprueba que cantidades inválidas no corrompan el inventario y se devuelva el sobrante.
TEST(InventoryTest, RejectsInvalidStacksAndKeepsOverflow)
{
	Inventory inventory{ 2 };

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 1 }, 0), 1);
	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 0 }, 10), 0);
	EXPECT_EQ(inventory.add(ItemStack{ core::ItemId{}, 6 }, 10), 6);

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 30 }, 10), 10);
}

// Comprueba que retirar artículos reduzca el stack y vacíe el espacio al agotarlo.
TEST(InventoryTest, RemovesAndClearsSlots)
{
	Inventory inventory{ 2 };
	(void)inventory.add(ItemStack{ ITEM_A, 10 }, 20);

	EXPECT_EQ(inventory.remove(0, 3), 3);
	EXPECT_EQ(inventory.at(0).quantity, 7);

	EXPECT_EQ(inventory.remove(0, 100), 7);
	EXPECT_TRUE(inventory.at(0).empty());
	EXPECT_TRUE(inventory.at(0).id.value().empty());

	EXPECT_EQ(inventory.remove(5, 1), 0);
	EXPECT_EQ(inventory.remove(0, 1), 0);
}

// Comprueba que mover artículos use espacios vacíos y que intercambie stacks distintos.
TEST(InventoryTest, MovesBetweenEmptySlotsAndSwapsDifferentItems)
{
	Inventory inventory{ 3 };
	(void)inventory.add(ItemStack{ ITEM_A, 4 }, 20);
	(void)inventory.add(ItemStack{ ITEM_B, 2 }, 20);

	ASSERT_TRUE(inventory.move(0, 2));
	EXPECT_TRUE(inventory.at(0).empty());
	EXPECT_EQ(inventory.at(2).id, ITEM_A);
	EXPECT_EQ(inventory.at(2).quantity, 4);

	ASSERT_TRUE(inventory.move(1, 2));
	EXPECT_EQ(inventory.at(1).id, ITEM_A);
	EXPECT_EQ(inventory.at(2).id, ITEM_B);
	EXPECT_EQ(inventory.at(2).quantity, 2);
}

// Comprueba que stacks del mismo artículo se fusionen sin exceder su límite.
TEST(InventoryTest, MergesSameItemRespectingMaxStack)
{
	Inventory inventory{ 2 };
	inventory.at(0) = domain::inventory::InventorySlot{ ITEM_A, 8, 10 };
	inventory.at(1) = domain::inventory::InventorySlot{ ITEM_A, 6, 10 };

	ASSERT_EQ(inventory.at(0).quantity, 8);
	ASSERT_EQ(inventory.at(1).quantity, 6);
	EXPECT_EQ(inventory.count(ITEM_A), 14);

	ASSERT_TRUE(inventory.move(1, 0));
	EXPECT_EQ(inventory.at(0).quantity, 10);
	EXPECT_EQ(inventory.at(1).quantity, 4);

	EXPECT_FALSE(inventory.move(1, 0));
	EXPECT_EQ(inventory.at(1).quantity, 4);
}

// Comprueba que el inventario de jugador limite a nueve los stacks distintos.
TEST(InventoryTest, HoldsAtMostNineDistinctStacks)
{
	Inventory inventory{ domain::inventory::HOTBAR_SLOTS };

	for (std::size_t i = 0; i < domain::inventory::HOTBAR_SLOTS; ++i) {
		const core::ItemId id{ "item_" + std::to_string(i) };
		EXPECT_EQ(inventory.add(ItemStack{ id, 1 }, 1), 0);
	}

	const core::ItemId extra{ "item_extra" };
	EXPECT_EQ(inventory.add(ItemStack{ extra, 1 }, 1), 1);
	EXPECT_EQ(inventory.count(extra), 0);
}

// Comprueba que ningún stack supere el máximo de cincuenta unidades.
TEST(InventoryTest, CapsStacksAtFiftyUnits)
{
	Inventory inventory{ 2 };

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 51 }, 99), 0);
	EXPECT_EQ(inventory.at(0).quantity, domain::item::MAX_STACK_SIZE);
	EXPECT_EQ(inventory.at(0).max_stack, domain::item::MAX_STACK_SIZE);
	EXPECT_EQ(inventory.at(1).quantity, 1);
	EXPECT_EQ(inventory.count(ITEM_A), 51);
}

// Comprueba que artículos de calidades distintas no se mezclen en un mismo stack.
TEST(InventoryTest, KeepsDifferentQualitiesInSeparateStacks)
{
	Inventory inventory{ 3 };

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 5, Quality::GOOD }, 10), 0);
	EXPECT_EQ(inventory.at(0).quantity, 5);
	EXPECT_EQ(inventory.at(0).quality, Quality::GOOD);

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 4, Quality::BASE }, 10), 0);
	EXPECT_EQ(inventory.at(0).quantity, 5);
	EXPECT_EQ(inventory.at(1).quantity, 4);
	EXPECT_EQ(inventory.at(1).quality, Quality::BASE);

	EXPECT_EQ(inventory.add(ItemStack{ ITEM_A, 2, Quality::GOOD }, 10), 0);
	EXPECT_EQ(inventory.at(0).quantity, 7);
	EXPECT_EQ(inventory.at(1).quantity, 4);

	EXPECT_EQ(inventory.free_space_for(ItemStack{ ITEM_A, 10,
						     Quality::PERFECT },
					   10),
		  10);
	EXPECT_EQ(inventory.free_space_for(ItemStack{ ITEM_A, 10,
						     Quality::GOOD },
					   10),
		  10);
	EXPECT_EQ(inventory.free_space_for(ItemStack{ ITEM_A, 1,
						     Quality::GOOD },
					   10),
		  1);
	EXPECT_EQ(inventory.free_space_for(ItemStack{ ITEM_A, 10,
						     Quality::BASE },
					   10),
		  10);
}

// Comprueba que mover artículos entre inventarios conserve su calidad.
TEST(InventoryTest, TransfersPreserveQuality)
{
	Inventory player{ 2 };
	Inventory destination{ 2 };
	player.at(0) = InventorySlot{ ITEM_A, 3, 10, Quality::AMAZING };

	ASSERT_TRUE(player.move_to(destination, 0, 0));
	EXPECT_EQ(destination.at(0).quality, Quality::AMAZING);
	EXPECT_EQ(destination.at(0).as_stack().quality, Quality::AMAZING);
	EXPECT_EQ(destination.at(0).as_stack().quantity, 3);
}

// Comprueba que se rechacen capacidades y posiciones de slot fuera de rango.
TEST(InventoryTest, RejectsInvalidCapacityAndSlots)
{
	EXPECT_THROW(Inventory{ 0 }, std::invalid_argument);

	Inventory inventory{ 1 };
	EXPECT_THROW((void)inventory.at(1), std::out_of_range);
	EXPECT_FALSE(inventory.move(0, 1));
	EXPECT_FALSE(inventory.move(1, 0));
}

// Comprueba que trasladar un stack entre inventarios actualice origen y destino.
TEST(InventoryTest, MovesStacksBetweenInventories)
{
	Inventory player{ 3 };
	Inventory chest{ 2 };
	player.at(0) = InventorySlot{ ITEM_A, 4, 10 };

	ASSERT_TRUE(player.move_to(chest, 0, 1));
	EXPECT_TRUE(player.at(0).empty());
	EXPECT_EQ(chest.at(1).id, ITEM_A);
	EXPECT_EQ(chest.at(1).quantity, 4);

	ASSERT_TRUE(chest.move_to(player, 1, 2));
	EXPECT_TRUE(chest.at(1).empty());
	EXPECT_EQ(player.at(2).id, ITEM_A);
	EXPECT_EQ(player.at(2).quantity, 4);

	EXPECT_FALSE(player.move_to(chest, 0, 0));
	EXPECT_FALSE(player.move_to(chest, 0, 5));
	EXPECT_FALSE(player.move_to(chest, 5, 0));
}

// Comprueba que el traslado entre inventarios fusione iguales e intercambie distintos.
TEST(InventoryTest, MergesAndSwapsStacksBetweenInventories)
{
	Inventory player{ 2 };
	Inventory chest{ 2 };
	player.at(0) = InventorySlot{ ITEM_A, 8, 10 };
	chest.at(0) = InventorySlot{ ITEM_A, 6, 10 };

	ASSERT_TRUE(player.move_to(chest, 0, 0));
	EXPECT_EQ(chest.at(0).quantity, 10);
	EXPECT_EQ(player.at(0).quantity, 4);
	EXPECT_EQ(chest.at(0).id, ITEM_A);

	EXPECT_FALSE(player.move_to(chest, 0, 0));
	EXPECT_EQ(player.at(0).quantity, 4);

	player.at(0) = InventorySlot{ ITEM_A, 1, 10 };
	chest.at(1) = InventorySlot{ ITEM_B, 2, 5 };
	ASSERT_TRUE(player.move_to(chest, 0, 1));
	EXPECT_EQ(chest.at(1).id, ITEM_A);
	EXPECT_EQ(chest.at(1).quantity, 1);
	EXPECT_EQ(player.at(0).id, ITEM_B);
	EXPECT_EQ(player.at(0).quantity, 2);

	ASSERT_TRUE(player.move_to(player, 0, 1));
	EXPECT_TRUE(player.at(0).empty());
	EXPECT_EQ(player.at(1).id, ITEM_B);
	EXPECT_EQ(player.at(1).quantity, 2);
}
