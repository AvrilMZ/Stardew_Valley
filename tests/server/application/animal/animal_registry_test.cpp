#include "server/application/animal/animal_registry.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using application::animal::AnimalRegistry;
using domain::animal::AnimalDefinition;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId CHICKEN_ITEM{ "chicken" };
const core::ItemId EGG{ "egg" };
const core::ItemId COW_ITEM{ "cow" };
const core::ItemId MILK{ "milk" };

application::item::ItemRegistry items()
{
	return application::item::ItemRegistry{ std::vector<Item>{
		{ CHICKEN_ITEM, "Chicken", ItemCategory::Animal, 1, false, false },
		{ COW_ITEM, "Cow", ItemCategory::Animal, 1, false, false },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 50, true, true },
		{ MILK, "Milk", ItemCategory::AnimalProduct, 50, true, true },
	} };
}

GameConfig config_with_chicken()
{
	GameConfig config;
	config.animals["chicken"] = GameConfig::AnimalStats{
		.max_per_farm = 7,
		.production_days = 3,
		.move_speed_tiles_per_second = 1.75,
		.pause_min_seconds = 2.0,
		.pause_max_seconds = 4.5,
	};
	return config;
}

AnimalDefinition chicken(const std::uint32_t max = 4,
			 const std::uint32_t days = 2)
{
	return AnimalDefinition{ .species = core::AnimalId{ "chicken" },
				 .product_id = EGG,
				 .max_per_farm = max,
				 .production_days = days };
}
} // namespace

// Sólo los parámetros de divague se copian de game.toml; el resto de la
// definición (datos de consigna) queda intacto.
TEST(AnimalRegistryTest, UsesWanderStatsFromConfig)
{
	const auto registry_items = items();
	const auto config = config_with_chicken();
	const AnimalDefinition definition{ .species = core::AnimalId{ "chicken" },
					   .product_id = EGG };
	const AnimalRegistry registry{ { definition }, registry_items, config };

	const auto *found = registry.find(core::AnimalId{ "chicken" });
	ASSERT_NE(found, nullptr);
	EXPECT_DOUBLE_EQ(found->move_speed_tiles_per_second, 1.75);
	EXPECT_DOUBLE_EQ(found->pause_min_seconds, 2.0);
	EXPECT_DOUBLE_EQ(found->pause_max_seconds, 4.5);
	EXPECT_EQ(found->max_per_farm, 0U);
	EXPECT_EQ(found->production_days, 1U);
}

// Comprueba que el registro permita buscar una especie por sus cuatro claves.
TEST(AnimalRegistryTest, FindsDefinitionsBySpeciesItemAndProduct)
{
	const auto registry_items = items();
	const auto definition = chicken();
	const auto config = config_with_chicken();
	const AnimalRegistry registry{ { definition }, registry_items, config };

	ASSERT_EQ(registry.size(), 1U);
	EXPECT_EQ(registry.all().size(), 1U);

	const auto *found = registry.find(core::AnimalId{ "chicken" });
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->species.value(), "chicken");
	EXPECT_EQ(registry.find_by_id("chicken"), found);
	EXPECT_EQ(registry.find_by_item(CHICKEN_ITEM), found);
	EXPECT_EQ(registry.find_by_product(EGG), found);

	EXPECT_EQ(registry.find(core::AnimalId{ "cow" }), nullptr);
	EXPECT_EQ(registry.find_by_id("missing"), nullptr);
	EXPECT_EQ(registry.find_by_item(COW_ITEM), nullptr);
	EXPECT_EQ(registry.find_by_product(MILK), nullptr);
}
