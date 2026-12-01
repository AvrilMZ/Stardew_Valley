#include "server/application/mining/mining_service.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/domain/config/game_config.h"
#include "server/domain/player/player.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::inventory::InventoryService;
using application::item::ItemRegistry;
using application::mining::MiningResult;
using application::mining::MiningService;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::mining::MineralNode;
using domain::player::Player;
using domain::player::Vitals;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId CAVERN_ID{ 10 };
const core::ItemId PICKAXE{ "pickaxe" };
const core::ItemId SHOVEL{ "shovel" };
const core::ItemId COAL{ "coal" };
const core::ItemId LAPIS{ "lapis_lazuli" };
const core::ItemId SILVER{ "silver" };
const core::ItemId GOLD{ "gold" };

Item make_item(std::string id, std::string name, const ItemCategory category)
{
	Item item;
	item.id = core::ItemId{ std::move(id) };
	item.name = std::move(name);
	item.category = category;
	return item;
}

Item make_tool(std::string id, std::string name, std::string tool_kind)
{
	Item item =
		make_item(std::move(id), std::move(name), ItemCategory::Tool);
	item.max_stack = 1;
	item.sellable = false;
	item.discardable = false;
	item.tool_kind = std::move(tool_kind);
	return item;
}

ItemRegistry make_items()
{
	return ItemRegistry{ std::vector<Item>{
		make_tool("pickaxe", "Pickaxe", "pickaxe"),
		make_tool("shovel", "Shovel", "shovel"),
		make_item("coal", "Coal", ItemCategory::Material),
		make_item("lapis_lazuli", "Lapis Lazuli",
			  ItemCategory::Material),
		make_item("silver", "Silver", ItemCategory::Material),
		make_item("gold", "Gold", ItemCategory::Material),
	} };
}

GameConfig
make_config(const std::vector<std::pair<std::string, GameConfig::MineralStats> >
		    &minerals,
	    const std::uint32_t max_nodes = 4)
{
	GameConfig config;
	config.mining.spawn_density = 1.0;
	config.mining.max_nodes_per_zone = max_nodes;
	config.mining.minerals.clear();
	for (const auto &[id, stats] : minerals) {
		config.mining.minerals.emplace(id, stats);
	}
	return config;
}

GameConfig::MineralStats mineral(const std::int32_t weight,
				 const std::int32_t hits,
				 const double break_chance = 0.0,
				 const double orc_chance = 0.0,
				 const std::int32_t min_level = 0)
{
	return GameConfig::MineralStats{
		.spawn_weight = weight,
		.hits = hits,
		.break_chance = break_chance,
		.orc_herd_chance = orc_chance,
		.min_cavern_level = min_level,
	};
}

std::unique_ptr<Map> make_cavern(const int level = 1, const int size = 6)
{
	auto map = std::make_unique<Map>(
		CAVERN_ID, "Cavern Level " + std::to_string(level), size, size,
		MapType::Cavern, level);
	for (int y = 0; y < size; ++y) {
		for (int x = 0; x < size; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			tile.properties.mineral_zone = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

void give_selected(InventoryService &inventory, Player &player,
		   const core::ItemId &item_id)
{
	EXPECT_EQ(player.get_inventory().add({ item_id, 1, Quality::BASE }, 1),
		  0);
	EXPECT_TRUE(inventory.select_slot(PLAYER_ID, 0));
}

class MiningFixture {
    public:
	explicit MiningFixture(const GameConfig &config,
			       const int cavern_level = 1)
		: items(make_items())
		, building_config(config)
		, world(4.0)
		, inventory(players, items)
		, service(players, items, world, building_config)
	{
		player = &players.add(PLAYER_ID, "Player");
		player->set_position(MapPosition{ CAVERN_ID, { 2, 2 } });
		world.add_map(make_cavern(cavern_level));
	}

	Map *map()
	{
		return world.find_map(CAVERN_ID);
	}

	tests::FakePlayerManager players;
	ItemRegistry items;
	GameConfig building_config;
	World world;
	InventoryService inventory;
	MiningService service;
	Player *player{ nullptr };
};
} // namespace

// Comprueba que los minerales se generen en tiles marcados por el editor.
TEST(MiningServiceTest, SpawnsMineralsOnMarkedTiles)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };

	fixture.service.spawn_minerals();

	const Map *map = fixture.map();
	ASSERT_NE(map, nullptr);
	const std::vector<math::Coordinate> positions =
		map->mineral_positions();
	ASSERT_EQ(positions.size(), 4U);
	for (const math::Coordinate &position : positions) {
		EXPECT_TRUE(position.x >= 0 && position.x < map->get_width());
		EXPECT_TRUE(position.y >= 0 && position.y < map->get_height());
		ASSERT_NE(map->mineral_at(position), nullptr);
		EXPECT_EQ(map->mineral_at(position)->mineral_id, COAL);
	}
}

// Comprueba que los minerales aparezcan exclusivamente en casillas de zona mineralera.
TEST(MiningServiceTest, SpawnsOnlyOnTilesMarkedAsMineralZone)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	Map *map = fixture.map();
	ASSERT_NE(map, nullptr);

	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile = *map->tile_at({ x, y });
			tile.properties.mineral_zone = false;
			map->set_tile({ x, y }, tile);
		}
	}
	Tile marked = *map->tile_at({ 1, 1 });
	marked.properties.mineral_zone = true;
	map->set_tile({ 1, 1 }, marked);

	fixture.service.spawn_minerals();

	const auto positions = map->mineral_positions();
	ASSERT_EQ(positions.size(), 1U);
	EXPECT_EQ(positions.front(), (math::Coordinate{ 1, 1 }));
}

// Comprueba que sin el pico equipado la acción de minar no se dispare.
TEST(MiningServiceTest, RequiresThePickaxeToBeSelected)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { COAL, 1 }));
	give_selected(fixture.inventory, *fixture.player, SHOVEL);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	EXPECT_FALSE(result.handled);
	EXPECT_FALSE(result.success);
	EXPECT_NE(fixture.map()->mineral_at({ 2, 3 }), nullptr);
}

// Comprueba que el pico rompa una piedra de carbón en un golpe y entregue
// el material al inventario.
TEST(MiningServiceTest, CoalIsObtainedAfterOneHit)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { COAL, 1 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	ASSERT_TRUE(result.handled);
	ASSERT_TRUE(result.success);
	EXPECT_TRUE(result.depleted);
	EXPECT_TRUE(result.item_obtained);
	EXPECT_FALSE(result.broke);
	EXPECT_EQ(fixture.player->get_inventory().count(COAL), 1);
	EXPECT_EQ(fixture.map()->mineral_at({ 2, 3 }), nullptr);
}

// Comprueba que una piedra con varios golpes restantes no entregue el
// material hasta el último golpe.
TEST(MiningServiceTest, LapisRequiresSeveralHits)
{
	const GameConfig config =
		make_config({ { LAPIS.value(), mineral(100, 2, 0.0) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { LAPIS, 2 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult first =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });
	ASSERT_TRUE(first.success);
	EXPECT_FALSE(first.depleted);
	EXPECT_FALSE(first.item_obtained);
	EXPECT_EQ(first.hits_remaining, 1);
	EXPECT_EQ(fixture.player->get_inventory().count(LAPIS), 0);
	ASSERT_NE(fixture.map()->mineral_at({ 2, 3 }), nullptr);

	const MiningResult second =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });
	ASSERT_TRUE(second.success);
	EXPECT_TRUE(second.depleted);
	EXPECT_TRUE(second.item_obtained);
	EXPECT_EQ(fixture.player->get_inventory().count(LAPIS), 1);
	EXPECT_EQ(fixture.map()->mineral_at({ 2, 3 }), nullptr);
}

// Comprueba que un jugador sin energía no dañe la piedra ni consume golpes.
TEST(MiningServiceTest, DoesNotDamageAMineralWithoutEnergy)
{
	const GameConfig config =
		make_config({ { LAPIS.value(), mineral(100, 2) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { LAPIS, 2 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);
	fixture.player->set_vitals(Vitals{ .energy = 0 });

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.success);
	const MineralNode *node = fixture.map()->mineral_at({ 2, 3 });
	ASSERT_NE(node, nullptr);
	EXPECT_EQ(node->hits_remaining, 2);
	EXPECT_EQ(fixture.player->get_inventory().count(LAPIS), 0);
}

// Comprueba que la probabilidad de rotura del lapislázuli descarte el material.
TEST(MiningServiceTest, LapisCanBreakWithoutObtainingTheMaterial)
{
	const GameConfig config =
		make_config({ { LAPIS.value(), mineral(100, 1, 1.0) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { LAPIS, 1 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	ASSERT_TRUE(result.success);
	EXPECT_TRUE(result.depleted);
	EXPECT_TRUE(result.broke);
	EXPECT_FALSE(result.item_obtained);
	EXPECT_EQ(fixture.player->get_inventory().count(LAPIS), 0);
}

// Comprueba que la plata pueda desencadenar una manada de orcos sin impedir
// que el jugador obtenga el material.
TEST(MiningServiceTest, SilverCanTriggerAnOrcHerd)
{
	const GameConfig config =
		make_config({ { SILVER.value(), mineral(100, 1, 0.0, 1.0) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 2, 3 }, { SILVER, 1 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	ASSERT_TRUE(result.success);
	EXPECT_TRUE(result.item_obtained);
	EXPECT_TRUE(result.orc_herd);
	EXPECT_EQ(fixture.player->get_inventory().count(SILVER), 1);
}

// Comprueba que el oro sólo aparezca a partir de la quinta sala.
TEST(MiningServiceTest, GoldOnlySpawnsFromTheFifthCavernLevel)
{
	const GameConfig config =
		make_config({ { GOLD.value(), mineral(100, 1, 0.0, 0.0, 5) } });

	{
		MiningFixture fixture{ config, 4 };
		fixture.service.spawn_minerals();
		EXPECT_TRUE(fixture.map()->mineral_positions().empty());
	}

	{
		MiningFixture fixture{ config, 5 };
		fixture.service.spawn_minerals();
		EXPECT_FALSE(fixture.map()->mineral_positions().empty());
	}
}

// Comprueba que un click fuera del radio de acción no golpee la piedra.
TEST(MiningServiceTest, RejectsClicksOutsideTheActionRadius)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	ASSERT_TRUE(fixture.map()->place_mineral({ 0, 0 }, { COAL, 1 }));
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 0, 0 });

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.success);
	EXPECT_NE(fixture.map()->mineral_at({ 0, 0 }), nullptr);
}

// Comprueba que el click sobre un tile sin piedra no realice ninguna acción.
TEST(MiningServiceTest, DoesNothingOnATileWithoutAMineral)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	give_selected(fixture.inventory, *fixture.player, PICKAXE);

	const MiningResult result =
		fixture.service.use_selected_tool(PLAYER_ID, { 2, 3 });

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.success);
}

// Comprueba que al avanzar el día se renueven las piedras consumidas.
TEST(MiningServiceTest, RefreshesMineralsOnANewDay)
{
	const GameConfig config = make_config({ { "coal", mineral(100, 1) } });
	MiningFixture fixture{ config };
	fixture.service.spawn_minerals();

	Map *map = fixture.map();
	ASSERT_NE(map, nullptr);
	const std::size_t initial = map->mineral_positions().size();
	ASSERT_GT(initial, 0U);

	for (const math::Coordinate &position : map->mineral_positions()) {
		(void)map->hit_mineral(position, 99);
	}
	ASSERT_TRUE(map->mineral_positions().empty());

	fixture.service.spawn_minerals();

	EXPECT_EQ(map->mineral_positions().size(), initial);
}
