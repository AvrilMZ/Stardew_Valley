#include "server/application/farming/farm_service.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "server/application/command/use_item_cmd.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::command::UseItemCommand;
using application::farming::FarmService;
using application::farming::ToolUseResult;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::world::Map;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::ItemId SHOVEL{ "shovel" };
const core::ItemId HOE{ "hoe" };
const core::ItemId PICKAXE{ "pickaxe" };
const core::MapId FARM_ID{ 0 };

// cppcheck-suppress passedByValue
Item make_tool(const core::ItemId &id, const std::string_view name,
	       std::string tool_kind)
{
	Item item;
	item.id = id;
	item.name = name;
	item.category = ItemCategory::Tool;
	item.max_stack = 1;
	item.sellable = false;
	item.discardable = false;
	item.tool_kind = std::move(tool_kind);
	return item;
}

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		make_tool(SHOVEL, "Shovel", "shovel"),
		make_tool(HOE, "Hoe", "hoe"),
		make_tool(PICKAXE, "Pickaxe", "pickaxe"),
	} };
}

std::unique_ptr<Map> make_map(const MapType type)
{
	auto map = std::make_unique<Map>(
		FARM_ID, type == MapType::Farm ? "Farm" : "Town", 5, 5, type);

	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			tile.properties.tillable = true;
			tile.properties.plantable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

void give_selected(InventoryService &inventory, const core::PlayerId id,
		   const core::ItemId &item_id)
{
	EXPECT_EQ(inventory.add_item(id, item_id, 1, Quality::BASE), 0);
	EXPECT_TRUE(inventory.select_slot(id, 0));
}
} // namespace

// Comprueba que usar la pala labra el tile cliqueado, sin importar hacia
// dónde mira el jugador.
TEST(FarmServiceTest, TillsTheClickedTileWhenShovelIsSelected)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::North);

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	const ToolUseResult result =
		farm.use_selected_tool(player.get_id(), { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.success);

	const Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_TRUE(map->is_tilled(math::Coordinate{ 3, 2 }));
	EXPECT_FALSE(map->is_tilled(math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(map->can_till(math::Coordinate{ 3, 2 }));
}

TEST(FarmServiceTest, TillsTheClickedTileWhenHoeIsSelected)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), HOE);

	const ToolUseResult result =
		farm.use_selected_tool(player.get_id(), { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.success);
	EXPECT_TRUE(world.find_map(FARM_ID)->is_tilled({ 3, 2 }));
}

// Comprueba que el servicio no permita labrar en mapas que no sean granjas.
TEST(FarmServiceTest, CannotTillOutsideTheFarm)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::East);

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Town));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	const ToolUseResult result =
		farm.use_selected_tool(player.get_id(), { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.success);

	const Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_FALSE(map->is_tilled(math::Coordinate{ 3, 2 }));
}

// Comprueba que una herramienta distinta de la pala no active la acción de labrar.
TEST(FarmServiceTest, DoesNotTillWithAnotherTool)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::North);

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), PICKAXE);

	const ToolUseResult result =
		farm.use_selected_tool(player.get_id(), { 2, 1 });

	EXPECT_FALSE(result.handled);
	EXPECT_FALSE(result.success);

	const Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_FALSE(map->is_tilled(math::Coordinate{ 2, 1 }));
}

// Comprueba que la pala no cambie un tile que no admite labranza.
TEST(FarmServiceTest, DoesNotTillATileThatIsNotTillable)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::South);

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	auto map = make_map(MapType::Farm);
	Tile blocked{};
	blocked.properties.walkable = true;
	blocked.properties.tillable = false;
	map->set_tile(math::Coordinate{ 2, 3 }, blocked);
	world.add_map(std::move(map));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	EXPECT_FALSE(farm.till(player.get_id(), { 2, 3 }));
	EXPECT_FALSE(
		world.find_map(FARM_ID)->is_tilled(math::Coordinate{ 2, 3 }));
}

// Comprueba que no se pueda labrar un tile demasiado lejos del jugador.
TEST(FarmServiceTest, RejectsClickOutsideTheActionRadius)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	EXPECT_FALSE(farm.till(player.get_id(), { 0, 0 }));

	const Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_FALSE(map->is_tilled(math::Coordinate{ 0, 0 }));
}

// Comprueba que una coordenada fuera del mapa no se considere alcanzable.
TEST(FarmServiceTest, RejectsClickOutsideMapBounds)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	EXPECT_FALSE(farm.till(player.get_id(), { 7, 2 }));
}

// Comprueba que solo se pueda plantar después de labrar el tile.
TEST(FarmServiceTest, UntilledSoilCannotBePlanted)
{
	auto map = make_map(MapType::Farm);

	EXPECT_FALSE(map->can_plant(math::Coordinate{ 2, 2 }));

	ASSERT_TRUE(map->till(math::Coordinate{ 2, 2 }));
	EXPECT_TRUE(map->can_plant(math::Coordinate{ 2, 2 }));
}

// Comprueba que el comando de usar el objeto delegue la labranza a la pala seleccionada.
TEST(FarmServiceTest, UseItemCommandTillsWithTheSelectedShovel)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(domain::world::MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::West);

	const ItemRegistry items = make_registry();
	World world{ 4.0 };
	world.add_map(make_map(MapType::Farm));

	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world };
	give_selected(inventory, player.get_id(), SHOVEL);

	UseItemCommand command{ player.get_id(), inventory, { 1, 2 }, &farm };
	command.execute();

	const Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	EXPECT_TRUE(map->is_tilled(math::Coordinate{ 1, 2 }));
}
