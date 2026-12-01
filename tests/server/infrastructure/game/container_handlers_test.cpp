#include "server/infrastructure/game/command_handlers/container_handlers.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "server/application/decoration/decoration_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/item/item.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "tests/server/support/test_character.h"

namespace
{
using application::chest::CommonChestService;
using application::decoration::DecorationService;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::world::Map;
using domain::world::MapType;
using domain::world::World;
using infrastructure::game::ContainerHandlers;
using infrastructure::net::ClientsMonitor;
using application::chest::ChestSide;

const core::PlayerId PLAYER_ID{ 1 };
const core::MapId FARM_ID{ 0 };
const core::ItemId CHEST{ "chest" };
const core::ItemId ORE{ "ore" };

struct Fixture {
	World world{ 4.0 };
	ItemRegistry items{ std::vector<Item>{
		{ CHEST, "Chest", ItemCategory::Decoration, 1 },
		{ ORE, "Ore", ItemCategory::Material, 5 },
	} };
	PlayerInitializer initializer{ items, {}, 0, 0 };
	PlayerManager players{ world, initializer };
	DecorationService decoration{ players, items, world };
	InventoryService inventory{ players, items, 0 };
	CommonChestService chests{ world, inventory, 2.0 };
	ContainerHandlers handlers;
	ClientsMonitor monitor;
	domain::player::Player *player{ nullptr };
	core::PlaceableId chest_id{};

	Fixture()
	{
		auto map = std::make_unique<Map>(FARM_ID, "Farm", 5, 5,
						 MapType::Farm);
		for (int y = 0; y < map->get_height(); ++y) {
			for (int x = 0; x < map->get_width(); ++x) {
				domain::world::Tile tile{};
				tile.properties.walkable = true;
				map->set_tile(math::Coordinate{ x, y }, tile);
			}
		}
		world.add_map(std::move(map));
		player = &players.add(PLAYER_ID,
				      tests::make_character("Player"));

		const domain::item::Item *chest_def = items.find(CHEST);
		EXPECT_NE(chest_def, nullptr);
		(void)player->get_inventory().add({ CHEST, 1 },
						  chest_def->max_stack);
		EXPECT_TRUE(player->select_slot(0));
		const auto placed =
			decoration.place_selected(PLAYER_ID, { 1, 1 });
		EXPECT_TRUE(placed.placed);
		chest_id = placed.placeable_id;
		EXPECT_TRUE(chests.toggle(PLAYER_ID, { 1, 1 }).opened);
	}

	void give_ore(const std::uint16_t quantity)
	{
		const domain::item::Item *definition = items.find(ORE);
		ASSERT_NE(definition, nullptr);
		(void)player->get_inventory().add({ ORE, quantity },
						  definition->max_stack);
		(void)player->select_slot(0);
	}

	domain::decoration::Chest *placed_chest()
	{
		Map *map = world.find_map(FARM_ID);
		EXPECT_NE(map, nullptr);
		auto *chest = dynamic_cast<domain::decoration::Chest *>(
			map->find_placeable(chest_id));
		EXPECT_NE(chest, nullptr);
		return chest;
	}
};
} // namespace

// Clic jugador -> cofre con el stack completo.
TEST(ContainerHandlersTest, MovesTheWholeStackIntoTheChest)
{
	Fixture fixture;
	fixture.give_ore(3);

	fixture.handlers.handle_move(PLAYER_ID, ChestSide::Player, 0,
				     ChestSide::Container, 0, 0, fixture.chests,
				     fixture.monitor);

	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 0);
	ASSERT_NE(fixture.placed_chest(), nullptr);
	EXPECT_EQ(fixture.placed_chest()->get_inventory().count(ORE), 3);
}

// Clic cofre -> jugador con una cantidad parcial.
TEST(ContainerHandlersTest, MovesAPartialStackBackToThePlayer)
{
	Fixture fixture;
	fixture.give_ore(3);
	fixture.handlers.handle_move(PLAYER_ID, ChestSide::Player, 0,
				     ChestSide::Container, 0, 0, fixture.chests,
				     fixture.monitor);

	fixture.handlers.handle_move(PLAYER_ID, ChestSide::Container, 0,
				     ChestSide::Player, 0, 2, fixture.chests,
				     fixture.monitor);

	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 2);
	ASSERT_NE(fixture.placed_chest(), nullptr);
	EXPECT_EQ(fixture.placed_chest()->get_inventory().count(ORE), 1);
}

// Cerrar el popup deja al jugador sin cofre abierto.
TEST(ContainerHandlersTest, CloseClosesTheOpenChest)
{
	Fixture fixture;
	ASSERT_TRUE(fixture.chests.open_chest(PLAYER_ID).has_value());

	fixture.handlers.handle_close(PLAYER_ID, fixture.chests,
				      fixture.monitor);

	EXPECT_FALSE(fixture.chests.open_chest(PLAYER_ID).has_value());
}
