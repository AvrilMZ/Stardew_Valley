#include "server/application/farming/farm_service.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/quality.h"
#include "server/application/farming/crop_registry.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"
#include "../../../../server/domain/world/map/map.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::farming::CropRegistry;
using application::farming::FarmService;
using application::farming::WateringNotice;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using Crop = domain::farming::CropDefinition;
using domain::config::GameConfig;
using domain::config::ProductPrice;
using domain::farming::HarvestResult;
using domain::inventory::InventorySlot;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::item::MAX_STACK_SIZE;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId FARM_ID{ 0 };
const core::ItemId WATERING_CAN{ "watering_can" };
const core::ItemId STRAWBERRY_SEED{ "strawberry_seed" };
const core::ItemId STRAWBERRY{ "strawberry" };
const core::ItemId GREEN_ONION_SEED{ "green_onion_seed" };
const core::ItemId GREEN_ONION{ "green_onion" };
const math::Coordinate TARGET{ 3, 2 };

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

Item make_seed(const std::string &seed_id, const std::string &crop_id)
{
	Item seed = make_item(seed_id, "Seed", ItemCategory::Seed);
	seed.plant_id = core::ItemId{ crop_id };
	return seed;
}

ItemRegistry make_items()
{
	return ItemRegistry{ std::vector<Item>{
		make_tool("watering_can", "Watering Can", "watering_can"),
		make_seed("strawberry_seed", "strawberry"),
		make_item("strawberry", "Strawberry", ItemCategory::Crop),
		make_seed("green_onion_seed", "green_onion"),
		make_item("green_onion", "Green Onion", ItemCategory::Crop),
	} };
}

Crop make_strawberry()
{
	Crop crop;
	crop.id = "strawberry";
	crop.seed_id = STRAWBERRY_SEED;
	crop.product_id = STRAWBERRY;
	crop.growth_days = 4;
	crop.waterings_per_day = 2;
	crop.regrow_days = 2;
	crop.regrow_yield = 1;
	return crop;
}

Crop make_green_onion()
{
	Crop crop;
	crop.id = "green_onion";
	crop.seed_id = GREEN_ONION_SEED;
	crop.product_id = GREEN_ONION;
	crop.growth_days = 2;
	crop.waterings_per_day = 3;
	return crop;
}

GameConfig make_game_config()
{
	GameConfig config;
	config.prices.crops.emplace("strawberry",
				    ProductPrice{ .buy = 25, .sell = 12 });
	config.prices.crops.emplace("green_onion",
				    ProductPrice{ .buy = 12, .sell = 6 });
	config.quality_multipliers = {
		{ "base", 1.0 },    { "good", 1.25 },	{ "excellent", 2.0 },
		{ "amazing", 4.0 }, { "perfect", 8.0 },
	};
	return config;
}

std::unique_ptr<Map> make_farm()
{
	auto map = std::make_unique<Map>(FARM_ID, "Farm", 5, 5, MapType::Farm);
	for (int y = 0; y < map->get_height(); ++y) {
		for (int x = 0; x < map->get_width(); ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			tile.properties.tillable = true;
			tile.properties.plantable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	EXPECT_TRUE(map->till(TARGET));
	return map;
}

void give_seed(InventoryService &inventory, Player &player,
	       const core::ItemId &seed)
{
	EXPECT_EQ(player.get_inventory().add({ seed, 2, Quality::BASE },
					     MAX_STACK_SIZE),
		  0);
	ASSERT_TRUE(inventory.select_slot(PLAYER_ID, 0));
}

void give_watering_can(InventoryService &inventory, Player &player)
{
	EXPECT_EQ(player.get_inventory().add({ WATERING_CAN, 1, Quality::BASE },
					     1),
		  0);
	ASSERT_TRUE(inventory.select_slot(PLAYER_ID, 1));
}

void expect_product_quality(const Player &player,
			    const core::ItemId &product_id,
			    const Quality expected_quality)
{
	bool found = false;
	for (std::size_t slot = 0; slot < player.get_inventory().capacity();
	     ++slot) {
		const InventorySlot &current = player.get_inventory().at(slot);
		if (current.id == product_id) {
			found = true;
			EXPECT_EQ(current.quality, expected_quality);
		}
	}
	EXPECT_TRUE(found);
}
} // namespace

// Comprueba el ciclo completo de una frutilla: plantar, regar, crecer, cosechar y rebrotar.
TEST(FarmCropServiceTest, PlantsWatersGrowsHarvestsAndRegrowsStrawberry)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER_ID, "Player");
	player.set_position(MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::East);

	World world{ 4.0 };
	world.add_map(make_farm());

	const ItemRegistry items = make_items();
	const CropRegistry crops{ std::vector<Crop>{ make_strawberry() },
				  items };
	const GameConfig config = make_game_config();
	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world, &crops, config };

	give_seed(inventory, player, STRAWBERRY_SEED);
	const auto used_seed = farm.use_selected_tool(PLAYER_ID, TARGET);
	EXPECT_TRUE(used_seed.handled);
	EXPECT_TRUE(used_seed.success);
	EXPECT_EQ(player.get_inventory().count(STRAWBERRY_SEED), 1);

	Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	ASSERT_NE(map->crop_at(TARGET), nullptr);

	give_watering_can(inventory, player);
	EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
	EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
	EXPECT_FALSE(farm.use_selected_tool(PLAYER_ID, TARGET).success);

	std::vector<WateringNotice> notices = farm.advance_day();
	ASSERT_EQ(notices.size(), 1U);
	EXPECT_EQ(notices.front().map_id, FARM_ID);
	EXPECT_EQ(notices.front().coordinate, TARGET);
	EXPECT_EQ(notices.front().crop_id, "strawberry");
	EXPECT_EQ(notices.front().waterings_needed, 2);
	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_EQ(map->crop_at(TARGET)->get_growth_days_done(), 1);

	for (int day = 2; day <= 4; ++day) {
		SCOPED_TRACE(day);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		notices = farm.advance_day();
		if (day < 4) {
			ASSERT_EQ(notices.size(), 1U);
		}
	}

	EXPECT_TRUE(notices.empty());
	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_TRUE(map->crop_at(TARGET)->is_ready());

	const std::optional<HarvestResult> first =
		farm.harvest(PLAYER_ID, TARGET, 1.0);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ(first->product_id, STRAWBERRY);
	EXPECT_EQ(first->quantity, 1);
	EXPECT_EQ(first->quality, Quality::PERFECT);
	EXPECT_TRUE(first->regenerates);
	EXPECT_EQ(first->base_price, 12);
	EXPECT_DOUBLE_EQ(first->quality_multiplier, 8.0);
	EXPECT_EQ(first->unit_price, 96);
	EXPECT_EQ(first->total_price, 96);
	EXPECT_EQ(player.get_inventory().count(STRAWBERRY), 1);
	expect_product_quality(player, STRAWBERRY, Quality::PERFECT);

	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_TRUE(map->crop_at(TARGET)->is_regrowing());
	EXPECT_FALSE(map->crop_at(TARGET)->is_ready());

	for (int day = 0; day < 2; ++day) {
		SCOPED_TRACE(day);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		(void)farm.advance_day();
	}

	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_TRUE(map->crop_at(TARGET)->is_ready());

	const std::optional<HarvestResult> second =
		farm.harvest(PLAYER_ID, TARGET, 1.0);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ(second->quantity, 1);
	EXPECT_EQ(second->quality, Quality::PERFECT);
	EXPECT_EQ(second->unit_price, 96);
	EXPECT_EQ(second->total_price, 96);
	EXPECT_EQ(player.get_inventory().count(STRAWBERRY), 2);
}

// Comprueba que el servicio no entregue una cosecha antes de la madurez del cultivo.
TEST(FarmCropServiceTest, CannotHarvestBeforeTheCropIsReady)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER_ID, "Player");
	player.set_position(MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::East);

	World world{ 4.0 };
	world.add_map(make_farm());

	const ItemRegistry items = make_items();
	const CropRegistry crops{ std::vector<Crop>{ make_strawberry() },
				  items };
	const GameConfig config = make_game_config();
	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world, &crops, config };

	give_seed(inventory, player, STRAWBERRY_SEED);
	ASSERT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
	give_watering_can(inventory, player);

	for (int day = 0; day < 3; ++day) {
		SCOPED_TRACE(day);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		(void)farm.advance_day();
	}

	Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_FALSE(map->crop_at(TARGET)->is_ready());

	EXPECT_FALSE(farm.harvest(PLAYER_ID, TARGET, 1.0).has_value());
	EXPECT_EQ(player.get_inventory().count(STRAWBERRY), 0);
	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_FALSE(map->crop_at(TARGET)->was_harvested());
}

// Comprueba que una cebolla de verdeo desaparezca del tile tras una cosecha no regenerativa.
TEST(FarmCropServiceTest, GreenOnionIsRemovedAfterHarvest)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER_ID, "Player");
	player.set_position(MapPosition{ FARM_ID, { 2, 2 } });
	player.set_direction(core::Direction::East);

	World world{ 4.0 };
	world.add_map(make_farm());

	const ItemRegistry items = make_items();
	const CropRegistry crops{ std::vector<Crop>{ make_green_onion() },
				  items };
	const GameConfig config = make_game_config();
	InventoryService inventory{ players, items };
	FarmService farm{ players, items, world, &crops, config };

	give_seed(inventory, player, GREEN_ONION_SEED);
	ASSERT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
	give_watering_can(inventory, player);

	for (int day = 0; day < 2; ++day) {
		SCOPED_TRACE(day);
		for (int watering = 0; watering < 3; ++watering) {
			EXPECT_TRUE(farm.use_selected_tool(PLAYER_ID, TARGET)
					    .success);
		}
		EXPECT_FALSE(farm.use_selected_tool(PLAYER_ID, TARGET).success);
		(void)farm.advance_day();
	}

	Map *map = world.find_map(FARM_ID);
	ASSERT_NE(map, nullptr);
	ASSERT_NE(map->crop_at(TARGET), nullptr);
	EXPECT_TRUE(map->crop_at(TARGET)->is_ready());

	const std::optional<HarvestResult> harvest =
		farm.harvest(PLAYER_ID, TARGET, 1.0);
	ASSERT_TRUE(harvest.has_value());
	EXPECT_EQ(harvest->product_id, GREEN_ONION);
	EXPECT_FALSE(harvest->regenerates);
	EXPECT_EQ(harvest->base_price, 6);
	EXPECT_DOUBLE_EQ(harvest->quality_multiplier, 8.0);
	EXPECT_EQ(harvest->unit_price, 48);
	EXPECT_EQ(harvest->total_price, 48);
	EXPECT_EQ(player.get_inventory().count(GREEN_ONION), 1);
	EXPECT_EQ(map->crop_at(TARGET), nullptr);
}
