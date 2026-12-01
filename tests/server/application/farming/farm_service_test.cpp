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
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_worlds.h"

using application::command::UseItemCommand;
using application::farming::FarmService;
using application::farming::ToolUseResult;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER{ 1 };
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

std::unique_ptr<Map> make_map(const MapType type,
			      const core::MapId id = FARM_ID)
{
	auto map = std::make_unique<Map>(
		id, type == MapType::Farm ? "Farm" : "Town", 5, 5, type);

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
} // namespace

class FarmServiceTest : public ::testing::Test {
    protected:
	tests::FakePlayerManager players;
	ItemRegistry items{ make_registry() };
	World world{ 4.0 };
	GameConfig config;
	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world, nullptr, config };
	Player &player = players.add(PLAYER, "Player");

	FarmServiceTest()
	{
		world.add_map(make_map(MapType::Farm));
		player.set_position({ FARM_ID, { 2, 2 } });
	}

	void select(const core::ItemId &item)
	{
		ASSERT_EQ(
			player.get_inventory().add({ item, 1, Quality::BASE },
						   items.find(item)->max_stack),
			0);
		ASSERT_TRUE(inventory.select_slot(PLAYER, 0));
	}

	const Map &map() const
	{
		const Map *found = world.find_map(FARM_ID);
		EXPECT_NE(found, nullptr);
		return *found;
	}
};

// Comprueba que usar la pala labra el tile cliqueado, sin importar hacia dónde mira el jugador.
TEST_F(FarmServiceTest, TillsTheClickedTileWhenShovelIsSelected)
{
	player.set_direction(core::Direction::North);
	select(SHOVEL);

	const ToolUseResult result = farm.use_selected_tool(PLAYER, { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.success);
	EXPECT_TRUE(map().is_tilled({ 3, 2 }));
	EXPECT_FALSE(map().is_tilled({ 2, 2 }));
	EXPECT_FALSE(map().can_till({ 3, 2 }));
}

// Comprueba que usar el azadón también labre el tile cliqueado.
TEST_F(FarmServiceTest, TillsTheClickedTileWhenHoeIsSelected)
{
	select(HOE);

	const ToolUseResult result = farm.use_selected_tool(PLAYER, { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.success);
	EXPECT_TRUE(map().is_tilled({ 3, 2 }));
}

// Comprueba que el servicio no permita labrar en mapas que no sean granjas.
TEST_F(FarmServiceTest, CannotTillOutsideTheFarm)
{
	const core::MapId town{ 1 };
	world.add_map(make_map(MapType::Town, town));
	player.set_position({ town, { 3, 2 } });
	select(SHOVEL);

	const ToolUseResult result = farm.use_selected_tool(PLAYER, { 3, 2 });

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.success);
	EXPECT_FALSE(map().is_tilled({ 3, 2 }));
}

// Comprueba que una herramienta distinta de la pala no active la acción de labrar.
TEST_F(FarmServiceTest, DoesNotTillWithAnotherTool)
{
	select(PICKAXE);

	const ToolUseResult result = farm.use_selected_tool(PLAYER, { 2, 1 });

	EXPECT_FALSE(result.handled);
	EXPECT_FALSE(result.success);
	EXPECT_FALSE(map().is_tilled({ 2, 1 }));
}

// Comprueba que la pala no cambie un tile que no admite labranza.
TEST_F(FarmServiceTest, DoesNotTillATileThatIsNotTillable)
{
	Tile blocked{};
	blocked.properties.walkable = true;
	blocked.properties.tillable = false;
	world.find_map(FARM_ID)->set_tile({ 2, 3 }, blocked);
	select(SHOVEL);

	EXPECT_FALSE(farm.till(PLAYER, { 2, 3 }));
	EXPECT_FALSE(map().is_tilled({ 2, 3 }));
}

// Comprueba que no se pueda labrar un tile demasiado lejos del jugador.
TEST_F(FarmServiceTest, RejectsClickOutsideTheActionRadius)
{
	select(SHOVEL);

	EXPECT_FALSE(farm.till(PLAYER, { 0, 0 }));
	EXPECT_FALSE(map().is_tilled({ 0, 0 }));
}

// Comprueba que una coordenada fuera del mapa no se considere alcanzable.
TEST_F(FarmServiceTest, RejectsClickOutsideMapBounds)
{
	select(SHOVEL);

	EXPECT_FALSE(farm.till(PLAYER, { 7, 2 }));
}

// Comprueba que solo se pueda plantar después de labrar el tile.
TEST(FarmMapTest, UntilledSoilCannotBePlanted)
{
	auto map = make_map(MapType::Farm);

	EXPECT_FALSE(map->can_plant({ 2, 2 }));
	ASSERT_TRUE(map->till({ 2, 2 }));
	EXPECT_TRUE(map->can_plant({ 2, 2 }));
}

// Comprueba que el comando de usar el objeto delegue la labranza a la pala seleccionada.
TEST_F(FarmServiceTest, UseItemCommandTillsWithTheSelectedShovel)
{
	select(SHOVEL);

	UseItemCommand command{ PLAYER, inventory, { 1, 2 }, &farm };
	command.execute();

	EXPECT_TRUE(map().is_tilled({ 1, 2 }));
}
