#include "server/domain/decoration/chest.h"

#include <gtest/gtest.h>

#include <vector>

#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::inventory::InventoryService;
using application::item::ItemRegistry;
using domain::decoration::Chest;
using domain::item::Item;
using domain::item::ItemCategory;

// Comprueba que un cofre use la capacidad predeterminada cuando no se especifica otra.
TEST(ChestTest, UsesTheDefaultCapacity)
{
	Chest chest{ core::PlaceableId{ 1 }, domain::world::MapPosition{} };

	EXPECT_EQ(chest.get_type(), core::ItemId{ "chest" });
	EXPECT_EQ(chest.get_inventory().capacity(),
		  domain::decoration::CHEST_SLOTS);
	EXPECT_FALSE(chest.get_inventory().is_full());
}

// Comprueba que los artículos agregados queden almacenados en el inventario propio del cofre.
TEST(ChestTest, StoresItemsInItsOwnInventory)
{
	Chest chest{ core::PlaceableId{ 1 }, domain::world::MapPosition{}, 2 };
	const core::ItemId item{ "item_a" };

	EXPECT_EQ(chest.get_inventory().add({ item, 3 }, 5), 0);
	EXPECT_EQ(chest.get_inventory().count(item), 3);
	EXPECT_EQ(chest.get_inventory().at(0).id, item);
}

// Comprueba que el cofre exponga la interfaz común de contenedores.
TEST(ChestTest, ImplementsTheContainerCapability)
{
	Chest chest{ core::PlaceableId{ 1 }, domain::world::MapPosition{} };
	domain::capabilities::IContainer &container = chest;

	EXPECT_EQ(&container.get_inventory(), &chest.get_inventory());
}

// Comprueba que el inventario del jugador pueda interactuar con el cofre como contenedor.
TEST(ChestTest, WorksAsAContainerForThePlayerInventory)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	const core::ItemId item{ "item_a" };
	ItemRegistry items{ std::vector<Item>{
		{ item, "A", ItemCategory::Material, 5, false, false },
	} };
	InventoryService service{ players, items };
	Chest chest{ core::PlaceableId{ 1 }, domain::world::MapPosition{}, 2 };

	(void)service.add_item(player.get_id(), item, 7, Quality::BASE);

	EXPECT_EQ(service.store_item(player.get_id(), 0, chest, 3), 3);
	EXPECT_EQ(player.get_inventory().count(item), 4);
	EXPECT_EQ(chest.get_inventory().count(item), 3);

	EXPECT_EQ(service.take_item(player.get_id(), chest, 0, 2), 2);
	EXPECT_EQ(player.get_inventory().count(item), 6);
	EXPECT_EQ(chest.get_inventory().count(item), 1);

	EXPECT_TRUE(service.move_to_container(player.get_id(), 0, chest, 1));
	EXPECT_EQ(chest.get_inventory().at(1).id, item);
	EXPECT_TRUE(service.move_from_container(player.get_id(), chest, 1, 8));
	EXPECT_EQ(player.get_inventory().at(8).id, item);
}
