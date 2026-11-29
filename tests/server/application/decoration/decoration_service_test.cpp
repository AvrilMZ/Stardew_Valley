#include "server/application/decoration/decoration_service.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/config.h"
#include "server/application/command/use_item_cmd.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/item/item.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"

using application::decoration::DecorationService;
using application::decoration::PlacementStatus;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::world::Map;
using domain::world::MapType;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId FARM_ID{ 0 };
const core::MapId TOWN_ID{ 1 };
const core::ItemId CHAIR{ "chair" };
const core::ItemId CHEST{ "chest" };
const core::ItemId ORE{ "ore" };
const core::ItemId TOOL{ "tool" };

std::unique_ptr<Map> make_map(const core::MapId id, const MapType type)
{
	auto map = std::make_unique<Map>(id, "Map", 5, 5, type);
	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		{ CHAIR, "Chair", ItemCategory::Decoration, 1 },
		{ CHEST, "Chest", ItemCategory::Decoration, 1 },
		{ ORE, "Ore", ItemCategory::Material, 5 },
		{ TOOL, "Tool", ItemCategory::Tool, 1, false, false, false,
		  false },
	} };
}

struct Fixture {
	World world{ 4.0 };
	ItemRegistry items = make_registry();
	PlayerInitializer initializer{ items, {}, 0, 0 };
	PlayerManager players{ world, initializer };
	DecorationService service{ players, items, world };
	InventoryService inventory{ players, items, 0 };
	domain::player::Player *player{ nullptr };

	explicit Fixture(const MapType type = MapType::Farm)
	{
		world.add_map(make_map(FARM_ID, type));
		if (type != MapType::Farm) {
			world.add_map(make_map(TOWN_ID, MapType::Farm));
		}
		player = &players.add(PLAYER_ID, tests::make_character("Player"));
	}

	void give(const core::ItemId &item_id,
		  const std::uint16_t quantity = 1)
	{
		const domain::item::Item *definition = items.find(item_id);
		ASSERT_NE(definition, nullptr);
		(void)player->get_inventory().add(
			domain::item::ItemStack{ item_id, quantity },
			definition->max_stack);
		(void)player->select_slot(0);
	}
};
} // namespace

// Coloca el item seleccionado y descuenta exactamente una unidad.
TEST(DecorationServiceTest, PlacesSelectedDecorationAndConsumesOneUnit)
{
	Fixture fixture;
	fixture.give(CHAIR, 3);

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });

	ASSERT_TRUE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::Ok);
	EXPECT_EQ(result.item_id, CHAIR);
	EXPECT_EQ(result.position.map_id, FARM_ID);

	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_EQ(map->placeable_count(), 1U);
	ASSERT_NE(map->placeable_at({ 1, 1 }), nullptr);
	EXPECT_EQ(map->placeable_at({ 1, 1 })->get_type(), CHAIR);
	EXPECT_FALSE(map->is_walkable({ 1, 1 }));
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 2);
}

// No consume el item cuando la coordenada ya está ocupada.
TEST(DecorationServiceTest, KeepsItemWhenPositionIsOccupied)
{
	Fixture fixture;
	fixture.give(CHAIR, 2);

	ASSERT_TRUE(
		fixture.service.place_selected(PLAYER_ID, { 1, 1 }).placed);

	// El mueble no se apila: la segunda unidad quedó en otro slot.
	ASSERT_TRUE(fixture.player->select_slot(1));
	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::Occupied);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
}

// Rechaza items que no pertenecen a la categoría Decoration.
TEST(DecorationServiceTest, RejectsItemsThatAreNotDecorations)
{
	Fixture fixture;
	fixture.give(TOOL);

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::NotDecoration);
	EXPECT_EQ(fixture.player->get_inventory().count(TOOL), 1);
}

// Sólo la granja y los interiores permiten decorar.
TEST(DecorationServiceTest, RejectsMapsThatCannotBeDecorated)
{
	Fixture fixture{ MapType::Town };
	fixture.give(CHAIR);

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::InvalidMap);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
}

// Rechaza coordenadas fuera de los límites sin tocar el inventario.
TEST(DecorationServiceTest, RejectsOutOfBoundsCoordinates)
{
	Fixture fixture;
	fixture.give(CHAIR);

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { -1, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::OutOfBounds);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
}

// Un slot vacío o un jugador inexistente no producen cambios.
TEST(DecorationServiceTest, RejectsMissingPlayerAndEmptySlot)
{
	Fixture fixture;

	EXPECT_EQ(fixture.service.place_selected(core::PlayerId{ 99 }, { 1, 1 })
			  .status,
		  PlacementStatus::PlayerNotFound);
	EXPECT_EQ(fixture.service.place_selected(PLAYER_ID, { 1, 1 }).status,
		  PlacementStatus::EmptySlot);
}

// El comando de uso de item coloca la decoración sin consumirla como
// consumible genérico.
TEST(DecorationServiceTest, UseItemCommandPlacesSelectedDecoration)
{
	Fixture fixture;
	fixture.give(CHAIR);

	application::command::UseItemCommand command{
		PLAYER_ID, fixture.inventory, { 1, 1 }, nullptr,
		&fixture.service
	};
	command.execute();

	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_NE(map->placeable_at({ 1, 1 }), nullptr);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 0);
}

// Si la colocación falla, el comando no consume la decoración.
TEST(DecorationServiceTest, UseItemCommandKeepsDecorationWhenPlacementFails)
{
	Fixture fixture;
	fixture.give(CHAIR, 2);

	ASSERT_TRUE(
		fixture.service.place_selected(PLAYER_ID, { 1, 1 }).placed);
	ASSERT_TRUE(fixture.player->select_slot(1));

	application::command::UseItemCommand command{
		PLAYER_ID, fixture.inventory, { 1, 1 }, nullptr,
		&fixture.service
	};
	command.execute();

	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
}

// Un cofre colocado es un Placeable con inventario propio (IContainer).
TEST(DecorationServiceTest, PlacesChestAsAContainer)
{
	Fixture fixture;
	fixture.give(CHEST);

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });
	ASSERT_TRUE(result.placed);

	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	const auto *placed = map->placeable_at({ 1, 1 });
	ASSERT_NE(placed, nullptr);

	const auto *chest =
		dynamic_cast<const domain::decoration::Chest *>(placed);
	ASSERT_NE(chest, nullptr);
	EXPECT_EQ(chest->get_inventory().capacity(),
		  domain::decoration::Chest::CHEST_SLOTS);
	EXPECT_EQ(chest->get_type(), CHEST);
}

// El resto de las decoraciones siguen siendo objetos sin comportamiento.
TEST(DecorationServiceTest, PlacesOtherDecorationsAsPlainPlaceables)
{
	Fixture fixture;
	fixture.give(CHAIR);

	ASSERT_TRUE(
		fixture.service.place_selected(PLAYER_ID, { 1, 1 }).placed);

	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	const auto *placed = map->placeable_at({ 1, 1 });
	ASSERT_NE(placed, nullptr);
	EXPECT_EQ(dynamic_cast<const domain::decoration::Chest *>(placed),
		  nullptr);
}

// Recoger devuelve el objeto y vuelca el contenido del cofre al jugador.
TEST(DecorationServiceTest, PicksUpChestAndReturnsItsContents)
{
	Fixture fixture;
	fixture.give(CHEST);
	const auto placed_result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });
	ASSERT_TRUE(placed_result.placed);

	Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	auto *chest = dynamic_cast<domain::decoration::Chest *>(
		map->find_placeable(placed_result.placeable_id));
	ASSERT_NE(chest, nullptr);
	ASSERT_EQ(chest->get_inventory().add({ ORE, 3 }, 5), 0);

	const auto result = fixture.service.pick_up(PLAYER_ID, { 1, 1 });

	ASSERT_TRUE(result.picked_up);
	EXPECT_EQ(result.status, application::decoration::PickupStatus::Ok);
	EXPECT_EQ(result.item_id, CHEST);
	EXPECT_EQ(fixture.player->get_inventory().count(CHEST), 1);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 3);
	EXPECT_EQ(map->placeable_count(), 0U);
	EXPECT_TRUE(map->is_walkable({ 1, 1 }));
}

// Si el contenido no cabe, no se recoge nada y el cofre queda intacto.
TEST(DecorationServiceTest, KeepsChestWhenItsContentsDoNotFit)
{
	Fixture fixture;
	fixture.give(CHEST);
	{
		const domain::item::Item *definition = fixture.items.find(ORE);
		ASSERT_NE(definition, nullptr);
		for (std::size_t slot = 1; slot < 9; ++slot) {
			EXPECT_EQ(fixture.player->get_inventory().add(
					  { ORE, 5 }, definition->max_stack),
				  0);
		}
	}

	const auto placed_result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });
	ASSERT_TRUE(placed_result.placed);

	Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	auto *chest = dynamic_cast<domain::decoration::Chest *>(
		map->find_placeable(placed_result.placeable_id));
	ASSERT_NE(chest, nullptr);
	for (std::size_t slot = 0; slot < 9; ++slot) {
		ASSERT_EQ(chest->get_inventory().add({ ORE, 5 }, 5), 0);
	}

	const auto result = fixture.service.pick_up(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.picked_up);
	EXPECT_EQ(result.status, application::decoration::PickupStatus::NoSpace);
	EXPECT_NE(map->placeable_at({ 1, 1 }), nullptr);
	EXPECT_EQ(fixture.player->get_inventory().count(CHEST), 0);
	EXPECT_EQ(fixture.player->get_inventory().count(ORE), 40);
}

// La recogida exige el slot seleccionado vacío.
TEST(DecorationServiceTest, RejectsPickupWithAnItemSelected)
{
	Fixture fixture;
	fixture.give(CHAIR, 2);
	ASSERT_TRUE(
		fixture.service.place_selected(PLAYER_ID, { 1, 1 }).placed);
	// Las sillas no apilan: queda una en el slot 1. Hay que seleccionarla.
	ASSERT_TRUE(fixture.player->select_slot(1));

	const auto result = fixture.service.pick_up(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.picked_up);
	EXPECT_EQ(result.status,
		  application::decoration::PickupStatus::NotEmptySlot);
	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_NE(map->placeable_at({ 1, 1 }), nullptr);
}

// Cualquier decoración se puede recoger, no sólo los cofres.
TEST(DecorationServiceTest, PicksUpPlainDecorations)
{
	Fixture fixture;
	fixture.give(CHAIR);
	ASSERT_TRUE(
		fixture.service.place_selected(PLAYER_ID, { 1, 1 }).placed);

	const auto result = fixture.service.pick_up(PLAYER_ID, { 1, 1 });

	ASSERT_TRUE(result.picked_up);
	EXPECT_EQ(result.item_id, CHAIR);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_TRUE(map->is_walkable({ 1, 1 }));
}

// El jugador no puede quedar atrapado al bloquearse la tile donde está.
TEST(DecorationServiceTest, RejectsTileWherePlayerStands)
{
	Fixture fixture;
	fixture.give(CHAIR);
	fixture.player->set_units(
		math::Coordinate{ 2 * UNITS_PER_TILE, 1 * UNITS_PER_TILE });

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 2, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::Occupied);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_EQ(map->placeable_count(), 0U);
	EXPECT_TRUE(map->is_walkable({ 2, 1 }));
}

// Basta con que el área del jugador toque la tile, aunque su posición
// mayoritaria ya esté en la siguiente.
TEST(DecorationServiceTest, RejectsTileTouchedByStraddlingPlayer)
{
	Fixture fixture;
	fixture.give(CHAIR);
	fixture.player->set_units(math::Coordinate{
		1 * UNITS_PER_TILE + UNITS_PER_TILE / 2, 1 * UNITS_PER_TILE });

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 1, 1 });

	EXPECT_FALSE(result.placed);
	EXPECT_EQ(result.status, PlacementStatus::Occupied);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 1);
	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_EQ(map->placeable_count(), 0U);
}

// Un tile libre sigue aceptando la decoración con el jugador junto a ella.
TEST(DecorationServiceTest, PlacesDecorationNextToPlayer)
{
	Fixture fixture;
	fixture.give(CHAIR);
	fixture.player->set_units(
		math::Coordinate{ 2 * UNITS_PER_TILE, 1 * UNITS_PER_TILE });

	const auto result =
		fixture.service.place_selected(PLAYER_ID, { 4, 1 });

	ASSERT_TRUE(result.placed);
	const Map *map = fixture.world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_NE(map->placeable_at({ 4, 1 }), nullptr);
	EXPECT_EQ(fixture.player->get_inventory().count(CHAIR), 0);
}
