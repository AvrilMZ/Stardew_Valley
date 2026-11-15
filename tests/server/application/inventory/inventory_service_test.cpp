#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"

#include <gtest/gtest.h>

#include <vector>

#include "server/domain/decoration/chest.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::inventory::InventoryService;
using application::item::ItemRegistry;
using domain::decoration::Chest;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId ITEM_A{ "item_a" };
const core::ItemId ITEM_B{ "item_b" };
const core::ItemId CONSUMABLE{ "food" };
const core::ItemId STACKABLE{ "stackable" };
const core::ItemId TOOL{ "tool" };
const core::ItemId BED{ "bed" };

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		{ ITEM_A, "A", ItemCategory::Material, 5, false, false },
		{ ITEM_B, "B", ItemCategory::Material, 1, false, false },
		{ CONSUMABLE, "Food", ItemCategory::Crop, 10, true, true },
		{ STACKABLE, "Stackable", ItemCategory::Material },
		{ TOOL, "Tool", ItemCategory::Tool, 1, false, false, false,
		  false },
		{ BED, "Bed", ItemCategory::Decoration, 1, false, false, false,
		  false },
	} };
}
} // namespace

// Comprueba que se agreguen artículos y que se informe lo que no cabe o no es válido.
TEST(InventoryServiceTest, AddsItemsAndReportsOverflow)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	EXPECT_EQ(service.add_item(player.get_id(), ITEM_A, 7, Quality::BASE),
		  0);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 7);
	EXPECT_EQ(player.get_inventory().at(0).quantity, 5);
	EXPECT_EQ(player.get_inventory().at(1).quantity, 2);

	EXPECT_EQ(service.add_item(player.get_id(), core::ItemId{ "missing" },
				   3, Quality::BASE),
		  3);
	EXPECT_EQ(service.add_item(core::PlayerId{ 999 }, ITEM_A, 3,
				   Quality::BASE),
		  3);
}

// Comprueba que una cantidad mayor al máximo de stack se distribuya correctamente.
TEST(InventoryServiceTest, AddsFiftyOneIdenticalItemsAcrossTwoSlots)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	EXPECT_EQ(service.add_item(player.get_id(), STACKABLE, 51,
				   Quality::BASE),
		  0);

	const auto &inventory = player.get_inventory();
	EXPECT_EQ(inventory.capacity(), domain::inventory::HOTBAR_SLOTS);
	EXPECT_EQ(inventory.count(STACKABLE), 51);
	EXPECT_EQ(inventory.at(0).quantity, domain::item::MAX_STACK_SIZE);
	EXPECT_EQ(inventory.at(0).max_stack, domain::item::MAX_STACK_SIZE);
	EXPECT_EQ(inventory.at(1).quantity, 1);

	std::size_t used_slots = 0;
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		if (!inventory.at(slot).empty()) {
			++used_slots;
		}
	}
	EXPECT_EQ(used_slots, 2U);
}

// Comprueba la selección de espacios válidos y el movimiento de artículos entre ellos.
TEST(InventoryServiceTest, SelectsAndMovesItems)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(player.get_id(), ITEM_A, 3, Quality::BASE);

	EXPECT_TRUE(service.select_slot(player.get_id(), 8));
	EXPECT_FALSE(service.select_slot(player.get_id(), 9));
	EXPECT_EQ(player.get_selected_slot(), 8U);

	EXPECT_TRUE(service.move_item(player.get_id(), 0, 8));
	EXPECT_TRUE(player.get_inventory().at(0).empty());
	EXPECT_EQ(player.get_inventory().at(8).id, ITEM_A);
	EXPECT_TRUE(service.select_slot(player.get_id(), 8));
	ASSERT_NE(player.get_selected_item(), nullptr);
}

// Comprueba que se puedan retirar cantidades y soltar el resto del espacio.
TEST(InventoryServiceTest, RemovesAndDropsItems)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(player.get_id(), ITEM_A, 5, Quality::BASE);

	EXPECT_EQ(service.remove_item(player.get_id(), 0, 2), 2);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 3);

	const auto dropped = service.drop_item(player.get_id(), 0, 10);
	ASSERT_TRUE(dropped.has_value());
	EXPECT_EQ(dropped->id, ITEM_A);
	EXPECT_EQ(dropped->quantity, 3);
	EXPECT_TRUE(player.get_inventory().at(0).empty());

	EXPECT_FALSE(service.drop_item(player.get_id(), 0, 1).has_value());
}

// Comprueba que herramientas y camas no se puedan retirar ni soltar como artículos comunes.
TEST(InventoryServiceTest, ProtectsToolsAndBedFromRemoval)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(player.get_id(), TOOL, 1, Quality::BASE);
	(void)service.add_item(player.get_id(), BED, 1, Quality::BASE);
	(void)service.add_item(player.get_id(), ITEM_A, 2, Quality::BASE);

	EXPECT_EQ(service.remove_item(player.get_id(), 0, 1), 0);
	EXPECT_FALSE(service.drop_item(player.get_id(), 0, 1).has_value());
	EXPECT_EQ(player.get_inventory().count(TOOL), 1);

	EXPECT_EQ(service.remove_item(player.get_id(), 1, 1), 0);
	EXPECT_FALSE(service.drop_item(player.get_id(), 1, 1).has_value());
	EXPECT_EQ(player.get_inventory().count(BED), 1);

	EXPECT_EQ(service.remove_item(player.get_id(), 2, 1), 1);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 1);

	EXPECT_TRUE(service.move_item(player.get_id(), 0, 8));
	EXPECT_EQ(player.get_inventory().at(8).id, TOOL);
}

// Comprueba que la transferencia actualice ambos inventarios y rechace transferirse a sí mismo.
TEST(InventoryServiceTest, TransfersItemsBetweenPlayers)
{
	tests::FakePlayerManager players;
	auto &source = players.add(core::PlayerId{ 1 },
				   tests::make_character("Source"));
	auto &target = players.add(core::PlayerId{ 2 },
				   tests::make_character("Target"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(source.get_id(), ITEM_A, 5, Quality::BASE);

	EXPECT_EQ(service.transfer_item(source.get_id(), target.get_id(), 0, 3),
		  3);
	EXPECT_EQ(source.get_inventory().count(ITEM_A), 2);
	EXPECT_EQ(target.get_inventory().count(ITEM_A), 3);

	EXPECT_EQ(service.transfer_item(source.get_id(), source.get_id(), 0, 1),
		  0);
}

// Comprueba que una transferencia fallida por falta de espacio no quite artículos al origen.
TEST(InventoryServiceTest, TransferReturnsItemsWhenTargetIsFull)
{
	tests::FakePlayerManager players;
	auto &source = players.add(core::PlayerId{ 1 },
				   tests::make_character("Source"));
	auto &target = players.add(core::PlayerId{ 2 },
				   tests::make_character("Target"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(source.get_id(), ITEM_A, 5, Quality::BASE);
	const auto target_capacity = target.get_inventory().capacity();
	(void)service.add_item(target.get_id(), ITEM_B,
			       static_cast<std::uint16_t>(target_capacity),
			       Quality::BASE);

	ASSERT_TRUE(target.get_inventory().is_full());
	EXPECT_EQ(service.transfer_item(source.get_id(), target.get_id(), 0, 2),
		  0);
	EXPECT_EQ(source.get_inventory().count(ITEM_A), 5);
	EXPECT_EQ(target.get_inventory().count(ITEM_A), 0);
}

// Comprueba que solo se usen objetos utilizables y que el consumible reduzca su stack.
TEST(InventoryServiceTest, UsesOnlyUsableItemsAndConsumesConsumables)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };

	(void)service.add_item(player.get_id(), ITEM_A, 1, Quality::BASE);
	EXPECT_FALSE(service.use_selected(player.get_id()).used);

	(void)service.add_item(player.get_id(), CONSUMABLE, 2, Quality::BASE);
	(void)service.move_item(player.get_id(), 1, 0);
	EXPECT_TRUE(service.select_slot(player.get_id(), 0));

	const auto use = service.use_selected(player.get_id());
	EXPECT_TRUE(use.used);
	EXPECT_TRUE(use.consumed);
	EXPECT_EQ(use.remaining, 1);
	EXPECT_EQ(player.get_inventory().count(CONSUMABLE), 1);
}

// Comprueba que usar un objeto consuma la energía de acción configurada.
TEST(InventoryServiceTest, UsingAnItemConsumesActionEnergy)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items, 10 };

	(void)service.add_item(player.get_id(), CONSUMABLE, 1);
	ASSERT_TRUE(service.select_slot(player.get_id(), 0));
	ASSERT_EQ(player.get_energy(), 100);

	const auto use = service.use_selected(player.get_id());

	EXPECT_TRUE(use.used);
	EXPECT_EQ(player.get_energy(), 90);
}

// Comprueba que el servicio mueva artículos entre el inventario del jugador y un contenedor.
TEST(InventoryServiceTest, MovesItemsBetweenPlayerAndContainer)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };
	Chest container{ core::PlaceableId{ 1 }, domain::world::MapPosition{},
			 3 };

	(void)service.add_item(player.get_id(), ITEM_A, 3, Quality::BASE);

	EXPECT_TRUE(
		service.move_to_container(player.get_id(), 0, container, 2));
	EXPECT_TRUE(player.get_inventory().at(0).empty());
	EXPECT_EQ(container.get_inventory().at(2).id, ITEM_A);
	EXPECT_EQ(container.get_inventory().at(2).quantity, 3);

	EXPECT_TRUE(
		service.move_from_container(player.get_id(), container, 2, 5));
	EXPECT_TRUE(container.get_inventory().at(2).empty());
	EXPECT_EQ(player.get_inventory().at(5).id, ITEM_A);
	EXPECT_EQ(player.get_inventory().at(5).quantity, 3);

	EXPECT_FALSE(service.move_to_container(core::PlayerId{ 999 }, 0,
					       container, 0));
	EXPECT_FALSE(service.move_from_container(core::PlayerId{ 999 },
						 container, 0, 0));
}

// Comprueba que se puedan guardar y retirar cantidades parciales de un stack del contenedor.
TEST(InventoryServiceTest, StoresAndTakesPartialStacksFromContainer)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };
	Chest container{ core::PlaceableId{ 1 }, domain::world::MapPosition{},
			 2 };

	(void)service.add_item(player.get_id(), ITEM_A, 7, Quality::BASE);

	EXPECT_EQ(service.store_item(player.get_id(), 0, container, 3), 3);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 4);
	EXPECT_EQ(container.get_inventory().count(ITEM_A), 3);

	EXPECT_EQ(service.take_item(player.get_id(), container, 0, 2), 2);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 6);
	EXPECT_EQ(container.get_inventory().count(ITEM_A), 1);

	EXPECT_EQ(service.store_item(player.get_id(), 0, container, 0), 0);
	EXPECT_EQ(service.take_item(player.get_id(), container, 5, 1), 0);
}

// Comprueba que guardar en un contenedor lleno deje intacto el inventario del jugador.
TEST(InventoryServiceTest, StoreReturnsItemsWhenContainerIsFull)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService service{ players, items };
	Chest container{ core::PlaceableId{ 1 }, domain::world::MapPosition{},
			 1 };

	(void)service.add_item(player.get_id(), ITEM_A, 2, Quality::BASE);
	ASSERT_EQ(container.get_inventory().add({ ITEM_B, 1 }, 1), 0);
	ASSERT_TRUE(container.get_inventory().is_full());

	EXPECT_EQ(service.store_item(player.get_id(), 0, container, 2), 0);
	EXPECT_EQ(player.get_inventory().count(ITEM_A), 2);
	EXPECT_EQ(container.get_inventory().count(ITEM_A), 0);
}
