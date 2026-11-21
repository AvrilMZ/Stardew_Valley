#include "server/application/farming/crop_registry.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/domain/config/game_data.h"
#include "server/infrastructure/config/game_data_loader.h"

using application::farming::CropRegistry;
using application::item::ItemRegistry;
using Crop = domain::farming::CropDefinition;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
Item make_item(std::string id, std::string name, const ItemCategory category)
{
	Item item;
	item.id = core::ItemId{ std::move(id) };
	item.name = std::move(name);
	item.category = category;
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
		make_seed("strawberry_seed", "strawberry"),
		make_item("strawberry", "Strawberry", ItemCategory::Crop),
	} };
}

Crop make_crop()
{
	Crop crop;
	crop.id = "strawberry";
	crop.seed_id = core::ItemId{ "strawberry_seed" };
	crop.product_id = core::ItemId{ "strawberry" };
	crop.growth_days = 4;
	crop.waterings_per_day = 2;
	crop.regrow_days = 2;
	crop.regrow_yield = 1;
	return crop;
}
} // namespace

// Comprueba que el registro relaciona una semilla y su producto con el cultivo correcto.
TEST(CropRegistryTest, FindsCropsBySeedAndProduct)
{
	const ItemRegistry items = make_items();
	CropRegistry registry{ std::vector<Crop>{ make_crop() }, items };

	EXPECT_EQ(registry.size(), 1U);
	ASSERT_NE(registry.find_by_id("strawberry"), nullptr);
	ASSERT_NE(registry.find_by_seed(core::ItemId{ "strawberry_seed" }),
		  nullptr);
	ASSERT_NE(registry.find_by_product(core::ItemId{ "strawberry" }),
		  nullptr);
	EXPECT_EQ(registry.find_by_id("missing"), nullptr);
	EXPECT_EQ(registry.find_by_seed(core::ItemId{ "missing" }), nullptr);
	EXPECT_EQ(registry.find_by_product(core::ItemId{ "missing" }), nullptr);
}

// Comprueba que los cultivos de los datos del juego quedan disponibles para búsqueda.
TEST(CropRegistryTest, LoadsTheFourCropsFromBundledGameData)
{
	infrastructure::config::TomlGameDataLoader loader;
	const domain::config::GameData data =
		loader.load(SV_TEST_GAME_DATA_FILE);
	const ItemRegistry items{ data.items };
	CropRegistry registry{ data.crops, items };

	EXPECT_EQ(registry.size(), 4U);

	const auto *strawberry =
		registry.find_by_seed(core::ItemId{ "strawberry_seed" });
	ASSERT_NE(strawberry, nullptr);
	EXPECT_EQ(strawberry->growth_days, 4);
	EXPECT_EQ(strawberry->waterings_per_day, 2);
	EXPECT_EQ(strawberry->regrow_days, 2);

	const auto *onion =
		registry.find_by_seed(core::ItemId{ "green_onion_seed" });
	ASSERT_NE(onion, nullptr);
	EXPECT_EQ(onion->growth_days, 2);
	EXPECT_EQ(onion->waterings_per_day, 3);

	const auto *potato =
		registry.find_by_seed(core::ItemId{ "potato_seed" });
	ASSERT_NE(potato, nullptr);
	EXPECT_EQ(potato->growth_days, 3);
	EXPECT_TRUE(potato->tolerates_skipped_watering);

	const auto *pumpkin =
		registry.find_by_seed(core::ItemId{ "pumpkin_seed" });
	ASSERT_NE(pumpkin, nullptr);
	EXPECT_EQ(pumpkin->growth_days, 7);
	EXPECT_EQ(pumpkin->waterings_per_day, 1);
}

// Comprueba que no se acepten cultivos con referencias o parámetros inválidos.
TEST(CropRegistryTest, RejectsInconsistentDefinitions)
{
	const ItemRegistry items = make_items();

	Crop missing_seed = make_crop();
	missing_seed.seed_id = core::ItemId{ "missing" };
	EXPECT_THROW(CropRegistry(std::vector<Crop>{ missing_seed }, items),
		     std::invalid_argument);

	Crop wrong_seed_reference = make_crop();
	wrong_seed_reference.id = "potato";
	EXPECT_THROW(CropRegistry(std::vector<Crop>{ wrong_seed_reference },
				  items),
		     std::invalid_argument);

	Crop invalid_growth = make_crop();
	invalid_growth.growth_days = 0;
	EXPECT_THROW(CropRegistry(std::vector<Crop>{ invalid_growth }, items),
		     std::invalid_argument);

	Crop invalid_regrow = make_crop();
	invalid_regrow.regrow_yield = 0;
	EXPECT_THROW(CropRegistry(std::vector<Crop>{ invalid_regrow }, items),
		     std::invalid_argument);

	Crop duplicate = make_crop();
	EXPECT_THROW(CropRegistry(std::vector<Crop>{ make_crop(), duplicate },
				  items),
		     std::invalid_argument);
}
