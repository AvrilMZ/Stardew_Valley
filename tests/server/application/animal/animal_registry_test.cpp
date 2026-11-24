#include "server/application/animal/animal_registry.h"

#include <gtest/gtest.h>

#include <stdexcept>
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

AnimalDefinition chicken(const std::uint32_t max = 4,
			 const std::uint32_t days = 2)
{
	return AnimalDefinition{ .species = core::AnimalId{ "chicken" },
				 .product_id = EGG,
				 .max_per_farm = max,
				 .production_days = days };
}
} // namespace

// Comprueba que el registro permita buscar una especie por sus cuatro claves.
TEST(AnimalRegistryTest, FindsDefinitionsBySpeciesItemAndProduct)
{
	const auto registry_items = items();
	const auto definition = chicken();
	const GameConfig config;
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

// Comprueba que la configuración complete los valores de producción y divague ausentes.
TEST(AnimalRegistryTest, FillsMissingValuesFromConfig)
{
	GameConfig config;
	config.animals["chicken"] = { .max_per_farm = 6,
				      .production_days = 3,
				      .move_speed_tiles_per_second = 2.0,
				      .pause_min_seconds = 2.0,
				      .pause_max_seconds = 5.0 };

	const auto registry_items = items();
	const auto missing = chicken(0, 0);
	const AnimalRegistry registry{ { missing }, registry_items, config };

	const auto *found = registry.find(core::AnimalId{ "chicken" });
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->max_per_farm, 6U);
	EXPECT_EQ(found->production_days, 3U);
	EXPECT_DOUBLE_EQ(found->move_speed_tiles_per_second, 2.0);
	EXPECT_DOUBLE_EQ(found->pause_min_seconds, 2.0);
	EXPECT_DOUBLE_EQ(found->pause_max_seconds, 5.0);
}

// Comprueba que sin configuración se usen valores seguros de divague y un día de producción.
TEST(AnimalRegistryTest, UsesSafeDefaultsWithoutConfig)
{
	const auto registry_items = items();
	auto definition = chicken(3, 0);
	definition.move_speed_tiles_per_second = 0.0;
	definition.pause_min_seconds = 0.0;
	definition.pause_max_seconds = 0.0;

	const GameConfig config;
	const AnimalRegistry registry{ { definition }, registry_items, config };
	const auto *found = registry.find(core::AnimalId{ "chicken" });

	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->production_days, 1U);
	EXPECT_DOUBLE_EQ(found->move_speed_tiles_per_second, 1.0);
	EXPECT_DOUBLE_EQ(found->pause_min_seconds, 1.0);
	EXPECT_DOUBLE_EQ(found->pause_max_seconds, 1.0);
}

// Comprueba que se rechacen definiciones inválidas o duplicadas.
TEST(AnimalRegistryTest, RejectsInvalidDefinitions)
{
	const auto registry_items = items();
	const GameConfig config;
	const auto build = [&](const std::vector<AnimalDefinition> &definitions) {
		return AnimalRegistry(definitions, registry_items, config);
	};

	auto no_species = chicken();
	no_species.species = core::AnimalId{ "" };
	EXPECT_THROW(build({ no_species }), std::invalid_argument);

	EXPECT_THROW(build({ chicken(), chicken() }), std::invalid_argument);

	EXPECT_THROW(build({ { .species = core::AnimalId{ "ghost" },
			       .product_id = EGG,
			       .max_per_farm = 1,
			       .production_days = 1 } }),
		     std::invalid_argument);

	auto wrong_item = chicken();
	wrong_item.product_id = CHICKEN_ITEM;
	EXPECT_THROW(build({ wrong_item }), std::invalid_argument);

	const AnimalDefinition cow{ .species = core::AnimalId{ "cow" },
				    .product_id = EGG,
				    .max_per_farm = 1,
				    .production_days = 1 };
	EXPECT_THROW(build({ chicken(), cow }), std::invalid_argument);

	EXPECT_THROW(build({ chicken(0) }), std::invalid_argument);
}
