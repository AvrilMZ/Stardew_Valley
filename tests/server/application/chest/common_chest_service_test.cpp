#include "../../../../server/application/decoration/common_chest_service.h"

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
#include "tests/server/support/test_character.h"

namespace
{
using application::chest::ChestInteractionStatus;
using application::chest::ChestSide;
using application::chest::CommonChestService;
using application::decoration::DecorationService;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using domain::decoration::Chest;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::item::ItemStack;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

const core::PlayerId PLAYER_ID{ 1 };
const core::MapId FARM_ID{ 0 };
const core::ItemId CHEST{ "chest" };
const core::ItemId CHAIR{ "chair" };
const core::ItemId ORE{ "ore" };

std::unique_ptr<Map> make_map()
{
	auto map = std::make_unique<Map>(FARM_ID, "Farm", 5, 5, MapType::Farm);
	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		{ CHEST, "Chest", ItemCategory::Decoration, 1 },
		{ CHAIR, "Chair", ItemCategory::Decoration, 1 },
		{ ORE, "Ore", ItemCategory::Material, 5 },
	} };
}

struct Fixture {
	World world{ 4.0 };
	ItemRegistry items = make_registry();
	PlayerInitializer initializer{ items, {}, 0, 0 };
	PlayerManager players{ world, initializer };
	DecorationService decoration{ players, items, world };
	InventoryService inventory{ players, items, 0 };
	CommonChestService service{ world, inventory, 2.0 };
	Player *player{ nullptr };

	Fixture()
	{
		world.add_map(make_map());
		player = &players.add(PLAYER_ID,
				      tests::make_character("Player"));
	}

	void give(const core::ItemId &item_id, const std::uint16_t quantity = 1)
	{
		const Item *definition = items.find(item_id);
		ASSERT_NE(definition, nullptr);
		(void)player->get_inventory().add(
			ItemStack{ item_id, quantity }, definition->max_stack);
		(void)player->select_slot(0);
	}

	core::PlaceableId place_chest(const math::Coordinate &coordinate)
	{
		give(CHEST);
		const auto result =
			decoration.place_selected(PLAYER_ID, coordinate);
		EXPECT_TRUE(result.placed);
		return result.placeable_id;
	}

	Chest *chest_at(const core::PlaceableId id)
	{
		Map *map = world.find_map(FARM_ID);
		EXPECT_NE(map, nullptr);
		auto *chest = dynamic_cast<Chest *>(map->find_placeable(id));
		EXPECT_NE(chest, nullptr);
		return chest;
	}
};
} // namespace

// INTERACT sobre el cofre abre el popup y lo recuerda para ese jugador.
TEST(CommonChestServiceTest, ToggleOpensTheChest)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });

	const auto result = fixture.service.toggle(PLAYER_ID, { 1, 1 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.opened);
	EXPECT_FALSE(result.closed);
	EXPECT_EQ(result.placeable_id, chest_id);
	ASSERT_TRUE(fixture.service.open_chest(PLAYER_ID).has_value());
	EXPECT_EQ(*fixture.service.open_chest(PLAYER_ID), chest_id);
}

// Un segundo clic sobre el mismo cofre cierra el popup.
TEST(CommonChestServiceTest, ToggleAgainClosesTheSameChest)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);

	const auto result = fixture.service.toggle(PLAYER_ID, { 1, 1 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.closed);
	EXPECT_FALSE(result.opened);
	EXPECT_EQ(result.placeable_id, chest_id);
	EXPECT_FALSE(fixture.service.open_chest(PLAYER_ID).has_value());
}

// Clic en otro cofre cambia el contenedor activo.
TEST(CommonChestServiceTest, ToggleSwitchesToAnotherChest)
{
	Fixture fixture;
	const core::PlaceableId first = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	// El jugador aparece en {2, 2}: usar otra tile para no bloquearlo.
	const core::PlaceableId second = fixture.place_chest({ 3, 3 });

	const auto result = fixture.service.toggle(PLAYER_ID, { 3, 3 });

	EXPECT_TRUE(result.opened);
	EXPECT_NE(first, second);
	EXPECT_EQ(*fixture.service.open_chest(PLAYER_ID), second);
}

// Cerrar cierra el cofre que el jugador tenía abierto.
TEST(CommonChestServiceTest, CloseClosesTheOpenChest)
{
	Fixture fixture;
	fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);

	const auto result = fixture.service.close(PLAYER_ID);

	EXPECT_TRUE(result.closed);
	EXPECT_FALSE(fixture.service.open_chest(PLAYER_ID).has_value());
}

// Cerrar sin un cofre abierto no hace nada.
TEST(CommonChestServiceTest, CloseWithoutAnOpenChestDoesNothing)
{
	Fixture fixture;

	const auto result = fixture.service.close(PLAYER_ID);

	EXPECT_FALSE(result.closed);
	EXPECT_EQ(result.status, ChestInteractionStatus::NoOpenChest);
}

// Clic del popup: jugador -> cofre, primero el stack completo y luego parcial.
TEST(CommonChestServiceTest, MovesItemsFromPlayerToChest)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	fixture.give(ORE, 3);

	const auto all = fixture.service.move(PLAYER_ID, ChestSide::Player, 0,
					      ChestSide::Container, 0, 0);
	EXPECT_TRUE(all.handled);
	EXPECT_EQ(all.status, ChestInteractionStatus::Ok);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 0);
	ASSERT_NE(fixture.chest_at(chest_id), nullptr);
	EXPECT_EQ(fixture.chest_at(chest_id)->get_inventory().count(ORE), 3);

	fixture.give(ORE, 3);
	const auto part = fixture.service.move(PLAYER_ID, ChestSide::Player, 0,
					       ChestSide::Container, 0, 2);
	EXPECT_EQ(part.moved, 2);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 1);
	EXPECT_EQ(fixture.chest_at(chest_id)->get_inventory().count(ORE), 5);
}

// Clic del popup: cofre -> jugador, completo y parcial.
TEST(CommonChestServiceTest, MovesItemsFromChestToPlayer)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	ASSERT_NE(fixture.chest_at(chest_id), nullptr);
	ASSERT_EQ(fixture.chest_at(chest_id)->get_inventory().add({ ORE, 5 },
								  5),
		  0);

	const auto part = fixture.service.move(PLAYER_ID, ChestSide::Container,
					       0, ChestSide::Player, 0, 2);
	EXPECT_TRUE(part.handled);
	EXPECT_EQ(part.moved, 2);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 2);
	EXPECT_EQ(fixture.chest_at(chest_id)->get_inventory().count(ORE), 3);

	const auto all = fixture.service.move(PLAYER_ID, ChestSide::Container,
					      0, ChestSide::Player, 0, 0);
	EXPECT_TRUE(all.handled);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 5);
	EXPECT_EQ(fixture.chest_at(chest_id)->get_inventory().count(ORE), 0);
}

// Sin cofre abierto, los movimientos del popup se ignoran.
TEST(CommonChestServiceTest, IgnoresMovesWhenNoChestIsOpen)
{
	Fixture fixture;
	fixture.place_chest({ 1, 1 });
	fixture.give(ORE, 3);

	const auto result = fixture.service.move(PLAYER_ID, ChestSide::Player,
						 0, ChestSide::Container, 0, 0);

	EXPECT_FALSE(result.handled);
	EXPECT_EQ(result.status, ChestInteractionStatus::NoOpenChest);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 3);
}

// Slots fuera de rango se rechazan sin mover nada.
TEST(CommonChestServiceTest, RejectsOutOfRangeSlots)
{
	Fixture fixture;
	fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	fixture.give(ORE, 3);

	const auto result = fixture.service.move(
		PLAYER_ID, ChestSide::Player, 0, ChestSide::Container, 30, 0);

	EXPECT_TRUE(result.handled);
	EXPECT_EQ(result.status, ChestInteractionStatus::InvalidSlot);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 3);
}

// Recoger el cofre cierra el popup en la siguiente pasada de limpieza.
TEST(CommonChestServiceTest, PrunesChestsThatNoLongerExist)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	ASSERT_TRUE(map->remove_placeable(chest_id));

	const auto closed = fixture.service.prune_stale();

	ASSERT_EQ(closed.size(), 1U);
	EXPECT_EQ(closed[0].first, PLAYER_ID);
	EXPECT_EQ(closed[0].second, chest_id);
	EXPECT_FALSE(fixture.service.open_chest(PLAYER_ID).has_value());
}

// Alejarse del cofre también cierra el popup.
TEST(CommonChestServiceTest, PrunesChestsOutOfRange)
{
	Fixture fixture;
	const core::PlaceableId chest_id = fixture.place_chest({ 1, 1 });
	ASSERT_TRUE(fixture.service.toggle(PLAYER_ID, { 1, 1 }).opened);
	fixture.player->set_position({ FARM_ID, { 4, 4 } });

	const auto closed = fixture.service.prune_stale();

	ASSERT_EQ(closed.size(), 1U);
	EXPECT_EQ(closed[0].second, chest_id);
	EXPECT_FALSE(fixture.service.open_chest(PLAYER_ID).has_value());
}
