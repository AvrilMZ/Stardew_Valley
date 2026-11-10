#include "server/infrastructure/config/game_data_loader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "server/infrastructure/config/config_loader.h"

using domain::item::ItemCategory;
using infrastructure::config::ConfigError;
using infrastructure::config::TomlGameDataLoader;

namespace
{
class TempGameData {
    public:
	TempGameData(std::string filename, const std::string &contents)
		: path_(std::filesystem::path{ testing::TempDir() } /
			std::move(filename))
	{
		std::ofstream file{ path_ };
		if (!file) {
			throw std::runtime_error{
				"No se pudo crear el archivo temporal"
			};
		}
		file << contents;
	}

	~TempGameData()
	{
		std::error_code error;
		std::filesystem::remove(path_, error);
	}

	TempGameData(const TempGameData &) = delete;
	TempGameData &operator=(const TempGameData &) = delete;

	[[nodiscard]] std::string path() const
	{
		return path_.string();
	}

    private:
	std::filesystem::path path_;
};

} // namespace

// Comprueba que los datos TOML incluidos carguen artículos, cultivos y otros registros.
TEST(TomlGameDataLoaderTest, LoadsBundledGameData)
{
	TomlGameDataLoader loader;
	const auto data = loader.load(SV_TEST_GAME_DATA_FILE);

	const auto find_item = [&data](const std::string_view id)
		-> const domain::item::Item * {
		for (const auto &item : data.items) {
			if (item.id.value() == id) {
				return &item;
			}
		}
		return nullptr;
	};

	const auto find_crop = [&data](const std::string_view id)
		-> const domain::config::Crop * {
		for (const auto &crop : data.crops) {
			if (crop.id == id) {
				return &crop;
			}
		}
		return nullptr;
	};

	const auto find_animal = [&data](const std::string_view id)
		-> const domain::config::Animal * {
		for (const auto &animal : data.animals) {
			if (animal.id == id) {
				return &animal;
			}
		}
		return nullptr;
	};

	EXPECT_EQ(data.version, 1);
	EXPECT_EQ(data.items.size(), 21U);
	EXPECT_EQ(data.crops.size(), 4U);
	EXPECT_EQ(data.animals.size(), 2U);

	ASSERT_EQ(data.starting_items.size(), 4U);
	EXPECT_EQ(data.starting_items[0].value(), "pickaxe");
	EXPECT_EQ(data.starting_items[1].value(), "watering_can");
	EXPECT_EQ(data.starting_items[2].value(), "shovel");
	EXPECT_EQ(data.starting_items[3].value(), "sword");

	const auto *hoe = find_item("hoe");
	ASSERT_NE(hoe, nullptr);
	EXPECT_EQ(hoe->name, "Hoe");
	EXPECT_EQ(hoe->category, ItemCategory::Tool);
	EXPECT_EQ(hoe->max_stack, 1);
	EXPECT_FALSE(hoe->is_sellable());
	EXPECT_FALSE(hoe->is_discardable());
	ASSERT_TRUE(hoe->tool_kind.has_value());
	EXPECT_EQ(*hoe->tool_kind, "hoe");

	const auto *seed = find_item("strawberry_seed");
	ASSERT_NE(seed, nullptr);
	EXPECT_EQ(seed->category, ItemCategory::Seed);
	EXPECT_EQ(seed->max_stack, domain::item::MAX_STACK_SIZE);
	ASSERT_TRUE(seed->plant_id.has_value());
	EXPECT_EQ(seed->plant_id->value(), "strawberry");

	const auto *chest = find_item("chest");
	ASSERT_NE(chest, nullptr);
	EXPECT_EQ(chest->category, ItemCategory::Decoration);
	EXPECT_EQ(chest->max_stack, domain::item::MAX_STACK_SIZE);

	const auto *bed = find_item("bed");
	ASSERT_NE(bed, nullptr);
	EXPECT_EQ(bed->category, ItemCategory::Decoration);
	EXPECT_EQ(bed->max_stack, 1);
	EXPECT_FALSE(bed->is_sellable());
	EXPECT_FALSE(bed->is_discardable());

	const auto *shovel = find_item("shovel");
	ASSERT_NE(shovel, nullptr);
	EXPECT_EQ(shovel->name, "Shovel");
	EXPECT_EQ(shovel->category, ItemCategory::Tool);
	EXPECT_EQ(shovel->max_stack, 1);
	EXPECT_FALSE(shovel->is_sellable());
	EXPECT_FALSE(shovel->is_discardable());
	ASSERT_TRUE(shovel->tool_kind.has_value());
	EXPECT_EQ(*shovel->tool_kind, "shovel");

	const auto *strawberry = find_crop("strawberry");
	ASSERT_NE(strawberry, nullptr);
	EXPECT_EQ(strawberry->seed_id.value(), "strawberry_seed");
	EXPECT_EQ(strawberry->product_id.value(), "strawberry");
	EXPECT_EQ(strawberry->growth_days, 4);
	EXPECT_EQ(strawberry->waterings_per_day, 2);
	EXPECT_EQ(strawberry->regrow_days, 2);
	EXPECT_EQ(strawberry->regrow_yield, 1);

	const auto *potato = find_crop("potato");
	ASSERT_NE(potato, nullptr);
	EXPECT_TRUE(potato->tolerates_skipped_watering);

	const auto *cow = find_animal("cow");
	ASSERT_NE(cow, nullptr);
	EXPECT_EQ(cow->name, "Cow");
	EXPECT_EQ(cow->product_id.value(), "milk");
	EXPECT_TRUE(cow->requires_interaction);
	EXPECT_EQ(cow->interaction_name, "Milk");

	const auto *chicken = find_animal("chicken");
	ASSERT_NE(chicken, nullptr);
	EXPECT_EQ(chicken->product_id.value(), "egg");
	EXPECT_FALSE(chicken->requires_interaction);
}

// Comprueba que una categoría de artículo desconocida provoque un error de validación.
TEST(TomlGameDataLoaderTest, RejectsUnknownItemCategories)
{
	const TempGameData file{ "sv_game_data_bad_category.toml",
				 "version = 1\n"
				 "[[items]]\n"
				 "id = \"bad\"\n"
				 "name = \"Bad\"\n"
				 "category = \"unknown\"\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}

// Comprueba que el loader informe cuando faltan campos obligatorios de un artículo.
TEST(TomlGameDataLoaderTest, RejectsMissingRequiredItemFields)
{
	const TempGameData file{ "sv_game_data_missing_id.toml",
				 "version = 1\n"
				 "[[items]]\n"
				 "name = \"No ID\"\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}

// Comprueba que se rechace una configuración que referencia un artículo inicial inexistente.
TEST(TomlGameDataLoaderTest, RejectsUnknownStartingItem)
{
	const TempGameData file{ "sv_game_data_unknown_starting_item.toml",
				 "version = 1\n"
				 "starting_items = [\"missing\"]\n"
				 "[[items]]\n"
				 "id = \"known\"\n"
				 "name = \"Known\"\n"
				 "category = \"material\"\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}
