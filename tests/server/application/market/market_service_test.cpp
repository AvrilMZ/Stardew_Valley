#include "server/application/market/market_service.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "server/application/animal/animal_registry.h"
#include "server/application/animal/animal_service.h"
#include "server/application/item/item_registry.h"
#include "common/map_sheet.h"
#include "server/domain/animal/animal.h"
#include "server/domain/config/game_config.h"
#include "server/domain/item/item.h"
#include "server/domain/market/vendor.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/map_element.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::animal::AnimalRegistry;
using application::animal::AnimalService;
using application::item::ItemRegistry;
using application::market::MarketService;
using application::market::TradeStatus;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::market::CatalogRotation;
using domain::market::Vendor;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapType;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId TOWN_ID{ 1 };

const core::ItemId COW{ "cow" };
const core::ItemId CHICKEN{ "chicken" };
const core::ItemId COAL{ "coal" };
const core::ItemId STRAWBERRY{ "strawberry" };
const core::ItemId EGG{ "egg" };
const core::ItemId MILK{ "milk" };
const core::ItemId STRAWBERRY_SEED{ "strawberry_seed" };
const core::ItemId CHEST{ "chest" };
const core::ItemId BED{ "bed" };

Item make_item(const core::ItemId &id, std::string name,
	       const ItemCategory category, const std::uint16_t max_stack = 50,
	       const bool sellable = true)
{
	Item item;
	item.id = id;
	item.name = std::move(name);
	item.category = category;
	item.max_stack = max_stack;
	item.sellable = sellable;
	return item;
}

std::vector<Item> make_items()
{
	std::vector<Item> items;
	items.push_back(make_item(COW, "Cow", ItemCategory::Animal));
	items.push_back(make_item(CHICKEN, "Chicken", ItemCategory::Animal));
	items.push_back(make_item(COAL, "Coal", ItemCategory::Material));
	items.push_back(
		make_item(STRAWBERRY, "Strawberry", ItemCategory::Crop));
	items.push_back(make_item(EGG, "Egg", ItemCategory::AnimalProduct));
	items.push_back(make_item(MILK, "Milk", ItemCategory::AnimalProduct));
	items.push_back(make_item(STRAWBERRY_SEED, "Strawberry Seed",
				  ItemCategory::Seed));
	items.push_back(make_item(CHEST, "Chest", ItemCategory::Decoration));
	items.push_back(
		make_item(BED, "Bed", ItemCategory::Decoration, 1, false));
	for (int index = 0; index < 10; ++index) {
		items.push_back(make_item(
			core::ItemId{ "decor_" + std::to_string(index) },
			"Decoration " + std::to_string(index),
			ItemCategory::Decoration));
	}
	return items;
}

domain::config::GameConfig make_config()
{
	domain::config::GameConfig config;
	config.prices.animals["cow"] = { 80, 40 };
	config.prices.animals["chicken"] = { 20, 10 };
	config.prices.materials["coal"] = { 10, 5 };
	config.prices.crops["strawberry"] = { 25, 12 };
	config.prices.animal_products["egg"] = { 3, 1 };
	config.prices.animal_products["milk"] = { 6, 3 };
	config.prices.seeds["strawberry_seed"] = { 15, 7 };
	config.animals["cow"] = GameConfig::AnimalStats{ .max_per_farm = 5,
							.production_days = 2,
							.move_speed_tiles_per_second = 1.0,
							.pause_min_seconds = 1.0,
							.pause_max_seconds = 3.0 };
	config.animals["chicken"] = GameConfig::AnimalStats{
		.max_per_farm = 10,
		.production_days = 1,
		.move_speed_tiles_per_second = 1.0,
		.pause_min_seconds = 1.0,
		.pause_max_seconds = 3.0,
	};
	config.prices.decorations["chest"] = { 100, 50 };
	for (int index = 0; index < 10; ++index) {
		config.prices.decorations["decor_" + std::to_string(index)] = {
			50, 25
		};
	}
	config.quality_multipliers = {
		{ "base", 1.0 },    { "good", 1.25 },	{ "excellent", 2.0 },
		{ "amazing", 4.0 }, { "perfect", 8.0 },
	};
	config.market.robin_catalog_size = 7;
	return config;
}

Vendor make_vendor(std::string id, std::string name,
		   std::vector<core::ItemId> buys,
		   std::vector<core::ItemId> sells,
		   const CatalogRotation rotation = CatalogRotation::None)
{
	Vendor vendor;
	vendor.id = std::move(id);
	vendor.name = std::move(name);
	vendor.buys = std::move(buys);
	vendor.sells = std::move(sells);
	vendor.catalog_rotation = rotation;
	return vendor;
}

std::vector<Vendor> make_vendors()
{
	std::vector<core::ItemId> decorations;
	for (int index = 0; index < 10; ++index) {
		decorations.emplace_back("decor_" + std::to_string(index));
	}

	return {
		make_vendor("marnie", "Marnie", { COW, CHICKEN },
			    { COW, CHICKEN }),
		make_vendor("clint", "Clint", { COAL }, {}),
		make_vendor("pierre", "Pierre", { STRAWBERRY, EGG },
			    { STRAWBERRY_SEED }),
		make_vendor("robin", "Robin", {}, std::move(decorations),
			    CatalogRotation::Daily),
	};
}

std::unique_ptr<Map> make_town_map()
{
	return std::make_unique<Map>(TOWN_ID, "Town", 10, 10, MapType::Town);
}

void add_npc(Map &map, const math::Coordinate position,
	     const std::string &npc_id)
{
	MapElement element;
	element.type = MapElementType::Npc;
	element.position = position;
	element.npc_id = npc_id;
	map.add_element(std::move(element));
}

struct MarketFixture {
	tests::FakePlayerManager players;
	ItemRegistry items{ make_items() };
	domain::config::GameConfig config{ make_config() };
	World world{ 4.0 };
	std::vector<Vendor> vendors{ make_vendors() };
	std::unique_ptr<MarketService> market;
	Player *player{ nullptr };

	explicit MarketFixture(const bool with_npcs = true)
	{
		market = std::make_unique<MarketService>(
			players, items, config, vendors, &world);
		player = &players.add(PLAYER_ID, "Player");
		player->set_gold(1000);

		if (!with_npcs) {
			return;
		}

		// El editor exporta los NPC del pueblo; el jugador arranca al lado.
		std::unique_ptr<Map> town = make_town_map();
		for (const Vendor &vendor : vendors) {
			add_npc(*town, math::Coordinate{ 5, 5 }, vendor.id);
		}
		world.add_map(std::move(town));
		player->set_position(
			domain::world::MapPosition{ TOWN_ID, { 5, 5 } });
	}

	[[nodiscard]] Player &get_player() const
	{
		return *player;
	}

	[[nodiscard]] MarketService &service() const
	{
		return *market;
	}
};

// Fixture con el servicio de animales conectado: las compras depositan los
// animales en la granja compartida en vez de dar items al jugador.
struct AnimalMarketFixture : MarketFixture {
	AnimalRegistry animal_registry{
		{ { .species = core::AnimalId{ COW.value() },
		    .product_id = MILK,
		    .accumulates_products = false,
		    .max_per_farm = 5,
		    .production_days = 2 },
		  { .species = core::AnimalId{ CHICKEN.value() },
		    .product_id = EGG,
		    .accumulates_products = true,
		    .max_per_farm = 10,
		    .production_days = 1 } },
		items,
		config
	};
	AnimalService animals{ players, world, items, animal_registry };

	AnimalMarketFixture()
	{
		// El servicio sólo puede ubicar animales si existe un mapa de granja.
		world.add_map(tests::walkable_map(core::MapId{ 2 }, "Farm", 8,
						  8, MapType::Farm));
		market->set_animal_service(&animals);
	}
};
} // namespace

// Comprueba que Marnie venda animales y cobre el precio configurado.
TEST(MarketServiceTest, BuysAnimalsFromMarnie)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "marnie", COW);

	EXPECT_EQ(result.status, TradeStatus::OK);
	EXPECT_EQ(result.quantity, 1);
	EXPECT_EQ(result.total, 80);
	EXPECT_TRUE(result.animal);
	EXPECT_EQ(fixture.get_player().get_gold(), 920);
	EXPECT_EQ(fixture.animals.count(cow_id), 1U);
	EXPECT_EQ(fixture.get_player().get_inventory().count(COW), 0);
}

// Comprueba que la tienda incluya los precios de compra configurados.
TEST(MarketServiceTest, StockIncludesBuyPrices)
{
	MarketFixture fixture;

	const std::vector<application::market::StockEntry> stock =
		fixture.service().stock("marnie");

	ASSERT_EQ(stock.size(), 2U);
	EXPECT_EQ(stock[0].item_id, COW);
	EXPECT_EQ(stock[0].buy_price, 80);
	EXPECT_EQ(stock[1].item_id, CHICKEN);
	EXPECT_EQ(stock[1].buy_price, 20);
}

// Comprueba que no se pueda comprar sin oro suficiente.
TEST(MarketServiceTest, RejectsPurchaseWithoutEnoughGold)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };
	fixture.get_player().set_gold(10);

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "marnie", COW);

	EXPECT_EQ(result.status, TradeStatus::NOT_ENOUGH_GOLD);
	EXPECT_EQ(fixture.get_player().get_gold(), 10);
	EXPECT_EQ(fixture.animals.count(cow_id), 0U);
}

// Comprueba que no se pueda comprar un ítem si el inventario está lleno.
TEST(MarketServiceTest, RejectsPurchaseWithoutInventorySpace)
{
	MarketFixture fixture;
	auto &inventory = fixture.get_player().get_inventory();
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		EXPECT_EQ(
			inventory.add(domain::item::ItemStack{ BED, 1,
							       Quality::BASE },
				      1),
			0);
	}
	ASSERT_TRUE(inventory.is_full());

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "pierre", STRAWBERRY_SEED);

	EXPECT_EQ(result.status, TradeStatus::INVENTORY_FULL);
	EXPECT_EQ(fixture.get_player().get_gold(), 1000);
	EXPECT_EQ(inventory.count(STRAWBERRY_SEED), 0);
}

// Comprueba que no se pueda comprar un producto fuera del catálogo.
TEST(MarketServiceTest, RejectsItemsThatVendorDoesNotSell)
{
	MarketFixture fixture;

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "marnie", COAL);

	EXPECT_EQ(result.status, TradeStatus::NOT_SOLD);
	EXPECT_EQ(fixture.get_player().get_gold(), 1000);
}

// Comprueba que Clint compre minerales y que se aplique la calidad del slot.
TEST(MarketServiceTest, SellsMineralsToClintUsingSlotQuality)
{
	MarketFixture fixture;
	auto &inventory = fixture.get_player().get_inventory();
	ASSERT_EQ(inventory.add(domain::item::ItemStack{ COAL, 3,
							 Quality::EXCELLENT },
				50),
		  0);
	fixture.get_player().set_gold(100);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "clint", COAL, Quality::EXCELLENT, 2);

	EXPECT_EQ(result.status, TradeStatus::OK);
	// 5 de venta base * 2.0 (excelente) = 10 por unidad.
	EXPECT_EQ(result.total, 20);
	EXPECT_EQ(fixture.get_player().get_gold(), 120);
	EXPECT_EQ(inventory.count(COAL), 1);
}

// Comprueba que un vendedor no compre artículos ajenos a su catálogo.
TEST(MarketServiceTest, RejectsItemsThatVendorDoesNotBuy)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };
	ASSERT_EQ(fixture.animals.add(cow_id, 1).granted, 1U);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "clint", COW, Quality::BASE, 1);

	EXPECT_EQ(result.status, TradeStatus::NOT_BOUGHT);
	EXPECT_EQ(fixture.animals.count(cow_id), 1U);
	EXPECT_EQ(fixture.get_player().get_inventory().count(COW), 0);
}

// Comprueba que un vendedor que no compra animales no pueda quitarlos de la
// granja.
TEST(MarketServiceTest, RejectsSellingAnimalsToVendorsThatDoNotBuyThem)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };
	ASSERT_EQ(fixture.animals.add(cow_id, 1).granted, 1U);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "clint", COW, Quality::BASE, 1);

	EXPECT_EQ(result.status, TradeStatus::NOT_BOUGHT);
	EXPECT_EQ(fixture.animals.count(cow_id), 1U);
	EXPECT_EQ(fixture.get_player().get_gold(), 1000);
}

// Comprueba que Marnie recompre los animales que vende.
TEST(MarketServiceTest, SellsAnimalsBackToMarnie)
{
	AnimalMarketFixture fixture;
	const core::AnimalId chicken_id{ CHICKEN.value() };
	ASSERT_EQ(fixture.animals.add(chicken_id, 2).granted, 2U);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "marnie", CHICKEN, Quality::BASE, 1);

	EXPECT_EQ(result.status, TradeStatus::OK);
	EXPECT_EQ(result.total, 10);
	EXPECT_TRUE(result.animal);
	EXPECT_EQ(fixture.animals.count(chicken_id), 1U);
	EXPECT_EQ(fixture.get_player().get_gold(), 1010);
}

// Comprueba que no se pueda vender más de lo que hay en el slot.
TEST(MarketServiceTest, RejectsSellingMoreThanTheSlotContains)
{
	MarketFixture fixture;
	auto &inventory = fixture.get_player().get_inventory();
	ASSERT_EQ(
		inventory.add(domain::item::ItemStack{ COAL, 1, Quality::BASE },
			      50),
		0);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "clint", COAL, Quality::BASE, 2);

	EXPECT_EQ(result.status, TradeStatus::NOT_ENOUGH_ITEMS);
	EXPECT_EQ(inventory.count(COAL), 1);
}

// Comprueba que un slot inexistente sea rechazado sin modificar el inventario.
TEST(MarketServiceTest, RejectsInvalidInventorySlots)
{
	MarketFixture fixture;

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "clint", COAL, Quality::BASE, 1);

	EXPECT_EQ(result.status, TradeStatus::NOT_IN_INVENTORY);
	EXPECT_EQ(fixture.get_player().get_gold(), 1000);
}

// Comprueba que los artículos no vendibles no puedan entregarse al vendedor.
TEST(MarketServiceTest, RejectsNonSellableItems)
{
	MarketFixture fixture;
	auto &inventory = fixture.get_player().get_inventory();
	ASSERT_EQ(inventory.add(
			  domain::item::ItemStack{ BED, 1, Quality::BASE }, 1),
		  0);

	const application::market::TradeResult result = fixture.service().sell(
		PLAYER_ID, "pierre", BED, Quality::BASE, 1);

	EXPECT_EQ(result.status, TradeStatus::NOT_SELLABLE);
	EXPECT_EQ(inventory.count(BED), 1);
}

// Comprueba que Pierre compre cosechas y venda semillas.
TEST(MarketServiceTest, PierreTradesCropsAndSeeds)
{
	MarketFixture fixture;
	auto &inventory = fixture.get_player().get_inventory();
	ASSERT_EQ(inventory.add(domain::item::ItemStack{ STRAWBERRY, 2,
							 Quality::BASE },
				50),
		  0);
	fixture.get_player().set_gold(30);

	const application::market::TradeResult sale = fixture.service().sell(
		PLAYER_ID, "pierre", STRAWBERRY, Quality::BASE, 1);
	EXPECT_EQ(sale.status, TradeStatus::OK);
	EXPECT_EQ(sale.total, 12);
	EXPECT_EQ(fixture.get_player().get_gold(), 42);

	const application::market::TradeResult purchase =
		fixture.service().buy(PLAYER_ID, "pierre", STRAWBERRY_SEED, 2);
	EXPECT_EQ(purchase.status, TradeStatus::OK);
	EXPECT_EQ(purchase.total, 30);
	EXPECT_EQ(fixture.get_player().get_gold(), 12);
	EXPECT_EQ(inventory.count(STRAWBERRY_SEED), 2);
}

// Comprueba que el catálogo de Robin cambie de bloque al avanzar el día.
TEST(MarketServiceTest, RotatesRobinsCatalogEveryDay)
{
	MarketFixture fixture;

	const auto day_one = fixture.service().stock("robin");
	ASSERT_EQ(day_one.size(), 7U);
	EXPECT_EQ(day_one.front().item_id.value(), "decor_0");
	EXPECT_EQ(day_one.back().item_id.value(), "decor_6");

	fixture.service().set_day(2);
	const auto day_two = fixture.service().stock("robin");
	ASSERT_EQ(day_two.size(), 7U);
	EXPECT_EQ(day_two[0].item_id.value(), "decor_7");
	EXPECT_EQ(day_two[1].item_id.value(), "decor_8");
	EXPECT_EQ(day_two[2].item_id.value(), "decor_9");
	EXPECT_EQ(day_two[3].item_id.value(), "decor_0");
}

// Comprueba que comprar fuera de la rotación del día sea rechazado.
TEST(MarketServiceTest, RejectsItemsOutsideTheDailyRotation)
{
	MarketFixture fixture;
	fixture.service().set_day(2);

	// decor_0 vuelve a aparecer en el segundo día (rotación circular),
	// así que se usa decor_5, que sólo está en el primer bloque.
	const application::market::TradeResult result = fixture.service().buy(
		PLAYER_ID, "robin", core::ItemId{ "decor_5" });

	EXPECT_EQ(result.status, TradeStatus::NOT_SOLD);
}

// Comprueba que el jugador deba estar cerca del NPC para comerciar.
TEST(MarketServiceTest, RequiresProximityToVendorNpc)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };
	auto &player = fixture.get_player();
	player.set_position(domain::world::MapPosition{ TOWN_ID, { 0, 0 } });

	const application::market::TradeResult far =
		fixture.service().buy(PLAYER_ID, "marnie", COW);
	EXPECT_EQ(far.status, TradeStatus::TOO_FAR);
	EXPECT_EQ(player.get_gold(), 1000);
	EXPECT_EQ(fixture.animals.count(cow_id), 0U);

	player.set_position(domain::world::MapPosition{ TOWN_ID, { 5, 5 } });
	const application::market::TradeResult near =
		fixture.service().buy(PLAYER_ID, "marnie", COW);
	EXPECT_EQ(near.status, TradeStatus::OK);
	EXPECT_EQ(player.get_gold(), 920);
	EXPECT_EQ(fixture.animals.count(cow_id), 1U);
}

// Comprueba que no se pueda comerciar si el mapa no tiene el NPC del vendedor.
TEST(MarketServiceTest, RejectsTradesWithoutVendorNpc)
{
	MarketFixture fixture{ false };

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "marnie", COW);
	EXPECT_EQ(result.status, TradeStatus::TOO_FAR);
	EXPECT_FALSE(fixture.service().can_trade(PLAYER_ID, "marnie"));
	EXPECT_FALSE(fixture.service().vendor_position("marnie").has_value());
}

// Comprueba que la posición del NPC se pueda consultar con su identificador.
TEST(MarketServiceTest, FindsVendorPositionByNpcIdentity)
{
	MarketFixture fixture{ false };
	std::unique_ptr<Map> town = make_town_map();
	add_npc(*town, math::Coordinate{ 4, 6 }, "clint");
	fixture.world.add_map(std::move(town));

	const auto position = fixture.service().vendor_position("clint");

	ASSERT_TRUE(position.has_value());
	EXPECT_EQ(position->map_id, TOWN_ID);
	EXPECT_EQ(position->coordinate, math::Coordinate(4, 6));
	EXPECT_FALSE(fixture.service().vendor_position("marnie").has_value());
}

// Comprueba que no se use el asset del NPC para identificar al vendedor.
TEST(MarketServiceTest, DoesNotFindVendorPositionByAssetName)
{
	MarketFixture fixture{ false };
	std::unique_ptr<Map> town = make_town_map();
	MapElement element;
	element.type = MapElementType::Npc;
	element.position = math::Coordinate{ 2, 2 };
	element.tile.asset_id = MapSheet::NPC_MARNIE;
	town->add_element(std::move(element));
	fixture.world.add_map(std::move(town));
	const auto position = fixture.service().vendor_position("marnie");

	EXPECT_FALSE(position.has_value());
}

// Comprueba que las operaciones rechacen vendedores y jugadores inexistentes.
TEST(MarketServiceTest, RejectsUnknownVendorsAndPlayers)
{
	MarketFixture fixture;

	const application::market::TradeResult unknown_vendor =
		fixture.service().buy(PLAYER_ID, "missing", COW);
	EXPECT_EQ(unknown_vendor.status, TradeStatus::ERROR);

	const application::market::TradeResult unknown_player =
		fixture.service().buy(core::PlayerId{ 42 }, "marnie", COW);
	EXPECT_EQ(unknown_player.status, TradeStatus::ERROR);
}

// Comprueba que una cantidad cero no modifique nada.
TEST(MarketServiceTest, RejectsZeroQuantity)
{
	MarketFixture fixture;

	const application::market::TradeResult result =
		fixture.service().buy(PLAYER_ID, "marnie", COW, 0);

	EXPECT_EQ(result.status, TradeStatus::INVALID_QUANTITY);
	EXPECT_EQ(fixture.get_player().get_gold(), 1000);
}

// Comprueba que el bonus del centro comunitario se active el día siguiente,
// afecte compras y ventas, y expire al terminar ese día.
TEST(MarketServiceTest, AppliesNextDayMarketBonus)
{
	AnimalMarketFixture fixture;
	const core::AnimalId cow_id{ COW.value() };
	fixture.service().apply_next_day_bonus(0.5, 2.0);

	EXPECT_DOUBLE_EQ(fixture.service().current_buy_discount(), 0.0);
	EXPECT_DOUBLE_EQ(fixture.service().current_sell_bonus(), 1.0);

	fixture.service().set_day(2);
	EXPECT_DOUBLE_EQ(fixture.service().current_buy_discount(), 0.5);
	EXPECT_DOUBLE_EQ(fixture.service().current_sell_bonus(), 2.0);

	const auto stock = fixture.service().stock("marnie");
	ASSERT_EQ(stock.size(), 2U);
	EXPECT_EQ(stock[0].buy_price, 40);

	const application::market::TradeResult purchase =
		fixture.service().buy(PLAYER_ID, "marnie", COW);
	EXPECT_EQ(purchase.status, TradeStatus::OK);
	EXPECT_EQ(purchase.total, 40);
	EXPECT_EQ(fixture.get_player().get_gold(), 960);
	EXPECT_EQ(fixture.animals.count(cow_id), 1U);

	auto &inventory = fixture.get_player().get_inventory();
	ASSERT_EQ(inventory.add(domain::item::ItemStack{ STRAWBERRY, 1,
							 Quality::BASE },
				50),
		  0);
	const application::market::TradeResult sale = fixture.service().sell(
		PLAYER_ID, "pierre", STRAWBERRY, Quality::BASE, 1);
	EXPECT_EQ(sale.status, TradeStatus::OK);
	// 12 de venta base * 2.0 del bonus = 24 por unidad.
	EXPECT_EQ(sale.total, 24);
	EXPECT_EQ(fixture.get_player().get_gold(), 984);

	fixture.service().set_day(3);
	EXPECT_DOUBLE_EQ(fixture.service().current_buy_discount(), 0.0);
	EXPECT_DOUBLE_EQ(fixture.service().current_sell_bonus(), 1.0);
	EXPECT_EQ(fixture.service().stock("marnie")[0].buy_price, 80);
}

// Comprueba que un bonus con valores fuera de rango sea ignorado.
TEST(MarketServiceTest, IgnoresInvalidMarketBonus)
{
	MarketFixture fixture;
	fixture.service().apply_next_day_bonus(1.0, 2.0);
	fixture.service().apply_next_day_bonus(-0.1, 2.0);
	fixture.service().apply_next_day_bonus(0.5, 0.0);
	fixture.service().set_day(2);

	EXPECT_DOUBLE_EQ(fixture.service().current_buy_discount(), 0.0);
	EXPECT_DOUBLE_EQ(fixture.service().current_sell_bonus(), 1.0);
	EXPECT_EQ(fixture.service().stock("marnie")[0].buy_price, 80);
}
