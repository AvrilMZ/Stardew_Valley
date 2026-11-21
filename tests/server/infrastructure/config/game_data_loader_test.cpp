#include "server/infrastructure/config/game_data_loader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "server/infrastructure/config/config_loader.h"

using domain::community::KillCondition;
using domain::community::RequirementKind;
using domain::community::RewardKind;
using domain::item::ItemCategory;
using domain::market::CatalogRotation;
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

	const auto find_item = [&data](const std::string_view &id)
		-> const domain::item::Item * {
		for (const auto &item : data.items) {
			// cppcheck-suppress useStlAlgorithm
			if (item.id.value() == id) {
				return &item;
			}
		}
		return nullptr;
	};

	const auto find_crop = [&data](const std::string_view id)
		-> const domain::farming::CropDefinition * {
		for (const auto &crop : data.crops) {
			// cppcheck-suppress useStlAlgorithm
			if (crop.id == id) {
				return &crop;
			}
		}
		return nullptr;
	};

	const auto find_animal = [&data](const std::string_view id)
		-> const domain::animal::AnimalDefinition * {
		for (const auto &animal : data.animals) {
			// cppcheck-suppress useStlAlgorithm
			if (animal.species.value() == id) {
				return &animal;
			}
		}
		return nullptr;
	};

	const auto find_vendor = [&data](const std::string_view &id)
		-> const domain::market::Vendor * {
		for (const auto &vendor : data.vendors) {
			// cppcheck-suppress useStlAlgorithm
			if (vendor.id == id) {
				return &vendor;
			}
		}
		return nullptr;
	};

	const auto find_set = [&data](const std::string_view &id)
		-> const domain::community::CommunitySet * {
		for (const auto &set : data.community_sets) {
			// cppcheck-suppress useStlAlgorithm
			if (set.id == id) {
				return &set;
			}
		}
		return nullptr;
	};

	EXPECT_EQ(data.version, 1);
	EXPECT_EQ(data.items.size(), 25U);
	EXPECT_EQ(data.crops.size(), 4U);
	EXPECT_EQ(data.animals.size(), 2U);
	EXPECT_EQ(data.vendors.size(), 4U);

	ASSERT_EQ(data.starting_items.size(), 14U);
	EXPECT_EQ(data.starting_items[0].value(), "pickaxe");
	EXPECT_EQ(data.starting_items[1].value(), "watering_can");
	EXPECT_EQ(data.starting_items[2].value(), "shovel");
	EXPECT_EQ(data.starting_items[3].value(), "sword");
	for (std::size_t index = 4; index < data.starting_items.size();
	     ++index) {
		EXPECT_EQ(data.starting_items[index].value(),
			  "strawberry_seed");
	}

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
	EXPECT_EQ(cow->species.value(), "cow");
	EXPECT_EQ(cow->product_id.value(), "milk");
	EXPECT_TRUE(cow->requires_interaction);

	const auto *chicken = find_animal("chicken");
	ASSERT_NE(chicken, nullptr);
	EXPECT_EQ(chicken->product_id.value(), "egg");
	EXPECT_FALSE(chicken->requires_interaction);

	const auto *cow_item = find_item("cow");
	ASSERT_NE(cow_item, nullptr);
	EXPECT_EQ(cow_item->category, ItemCategory::Animal);

	const auto *chicken_item = find_item("chicken");
	ASSERT_NE(chicken_item, nullptr);
	EXPECT_EQ(chicken_item->category, ItemCategory::Animal);

	const auto *marnie = find_vendor("marnie");
	ASSERT_NE(marnie, nullptr);
	EXPECT_EQ(marnie->name, "Marnie");
	EXPECT_EQ(marnie->role, "rancher");
	EXPECT_TRUE(marnie->buys.empty());
	ASSERT_EQ(marnie->sells.size(), 2U);
	EXPECT_EQ(marnie->sells[0].value(), "cow");
	EXPECT_EQ(marnie->sells[1].value(), "chicken");
	EXPECT_EQ(marnie->catalog_rotation, CatalogRotation::None);

	const auto *clint = find_vendor("clint");
	ASSERT_NE(clint, nullptr);
	EXPECT_EQ(clint->buys.size(), 4U);
	EXPECT_TRUE(clint->sells.empty());

	const auto *pierre = find_vendor("pierre");
	ASSERT_NE(pierre, nullptr);
	EXPECT_EQ(pierre->buys.size(), 6U);
	EXPECT_EQ(pierre->sells.size(), 4U);

	const auto *robin = find_vendor("robin");
	ASSERT_NE(robin, nullptr);
	EXPECT_EQ(robin->catalog_rotation, CatalogRotation::Daily);
	ASSERT_EQ(robin->sells.size(), 3U);
	EXPECT_EQ(robin->sells[0].value(), "chest");
	EXPECT_EQ(robin->sells[1].value(), "chair");
	EXPECT_EQ(robin->sells[2].value(), "lamp");

	const auto *chair = find_item("chair");
	ASSERT_NE(chair, nullptr);
	EXPECT_EQ(chair->category, ItemCategory::Decoration);
	EXPECT_EQ(chair->max_stack, 1);

	ASSERT_EQ(data.community_sets.size(), 5U);

	const auto *crops_set = find_set("crops_set");
	ASSERT_NE(crops_set, nullptr);
	EXPECT_EQ(crops_set->name, "Crops Set");
	ASSERT_EQ(crops_set->requirements.size(), 4U);
	for (const auto &requirement : crops_set->requirements) {
		EXPECT_EQ(requirement.kind, RequirementKind::Item);
		EXPECT_EQ(requirement.quantity, 3);
		EXPECT_EQ(requirement.min_quality, Quality::AMAZING);
	}
	EXPECT_EQ(crops_set->requirements[0].item_id.value(), "strawberry");
	EXPECT_EQ(crops_set->requirements[3].item_id.value(), "pumpkin");
	EXPECT_EQ(crops_set->reward.kind, RewardKind::Seeds);
	EXPECT_EQ(crops_set->reward.seeds_each, 5);
	ASSERT_EQ(crops_set->reward.seeds.size(), 4U);
	EXPECT_EQ(crops_set->reward.seeds[0].value(), "strawberry_seed");

	const auto *metals_set = find_set("metals_set");
	ASSERT_NE(metals_set, nullptr);
	ASSERT_EQ(metals_set->requirements.size(), 4U);
	EXPECT_EQ(metals_set->requirements[0].item_id.value(), "coal");
	EXPECT_EQ(metals_set->requirements[0].quantity, 10);
	EXPECT_EQ(metals_set->requirements[0].min_quality, Quality::BASE);
	EXPECT_EQ(metals_set->reward.kind, RewardKind::Gold);
	EXPECT_EQ(metals_set->reward.amount, 500);

	const auto *animal_set = find_set("animal_products_set");
	ASSERT_NE(animal_set, nullptr);
	ASSERT_EQ(animal_set->requirements.size(), 2U);
	EXPECT_EQ(animal_set->requirements[0].item_id.value(), "milk");
	EXPECT_EQ(animal_set->requirements[1].item_id.value(), "egg");
	EXPECT_EQ(animal_set->reward.kind, RewardKind::Animals);
	EXPECT_TRUE(animal_set->reward.fallback_to_gold_if_at_cap);
	ASSERT_EQ(animal_set->reward.animals.size(), 2U);
	EXPECT_EQ(animal_set->reward.animals[0].animal_id.value(), "cow");
	EXPECT_EQ(animal_set->reward.animals[0].quantity, 1);
	EXPECT_EQ(animal_set->reward.animals[1].animal_id.value(), "chicken");
	EXPECT_EQ(animal_set->reward.animals[1].quantity, 2);

	const auto *combat_set = find_set("combat_set");
	ASSERT_NE(combat_set, nullptr);
	ASSERT_EQ(combat_set->requirements.size(), 4U);
	EXPECT_EQ(combat_set->requirements[0].kind, RequirementKind::KillEnemy);
	EXPECT_EQ(combat_set->requirements[0].enemy_id, "skeleton");
	EXPECT_EQ(combat_set->requirements[0].quantity, 3);
	EXPECT_EQ(combat_set->requirements[0].condition,
		  KillCondition::ConsecutiveRooms);
	EXPECT_EQ(combat_set->requirements[1].condition,
		  KillCondition::SamePair);
	EXPECT_EQ(combat_set->requirements[2].condition,
		  KillCondition::SameGroup);
	EXPECT_EQ(combat_set->requirements[3].kind,
		  RequirementKind::SurviveEnemy);
	EXPECT_EQ(combat_set->requirements[3].enemy_id, "skull");
	EXPECT_EQ(combat_set->requirements[3].condition,
		  KillCondition::NoDamageInRoom);
	EXPECT_EQ(combat_set->reward.kind, RewardKind::Stats);
	EXPECT_DOUBLE_EQ(combat_set->reward.health_pct, 0.25);
	EXPECT_DOUBLE_EQ(combat_set->reward.energy_pct, 0.25);

	const auto *money_set = find_set("money_set");
	ASSERT_NE(money_set, nullptr);
	ASSERT_EQ(money_set->requirements.size(), 1U);
	EXPECT_EQ(money_set->requirements[0].kind, RequirementKind::DonateGold);
	EXPECT_EQ(money_set->requirements[0].amount, 10000);
	EXPECT_EQ(money_set->reward.kind, RewardKind::MarketBonus);
	EXPECT_DOUBLE_EQ(money_set->reward.next_day_discount, 0.50);
	EXPECT_DOUBLE_EQ(money_set->reward.next_day_sell_bonus, 2.00);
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

// Comprueba que se rechace una rotación de catálogo desconocida.
TEST(TomlGameDataLoaderTest, RejectsUnknownCatalogRotation)
{
	const TempGameData file{ "sv_game_data_bad_rotation.toml",
				 "version = 1\n"
				 "[[items]]\n"
				 "id = \"chest\"\n"
				 "name = \"Chest\"\n"
				 "category = \"decoration\"\n"
				 "[[vendors]]\n"
				 "id = \"robin\"\n"
				 "name = \"Robin\"\n"
				 "sells = [\"chest\"]\n"
				 "catalogRotation = \"weekly\"\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}

// Comprueba que un vendedor no pueda referenciar artículos inexistentes.
TEST(TomlGameDataLoaderTest, RejectsUnknownVendorItem)
{
	const TempGameData file{ "sv_game_data_unknown_vendor_item.toml",
				 "version = 1\n"
				 "[[items]]\n"
				 "id = \"chest\"\n"
				 "name = \"Chest\"\n"
				 "category = \"decoration\"\n"
				 "[[vendors]]\n"
				 "id = \"robin\"\n"
				 "name = \"Robin\"\n"
				 "sells = [\"missing\"]\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}

// Comprueba que no se permitan identificadores de vendedor duplicados.
TEST(TomlGameDataLoaderTest, RejectsDuplicatedVendors)
{
	const TempGameData file{ "sv_game_data_duplicated_vendor.toml",
				 "version = 1\n"
				 "[[items]]\n"
				 "id = \"chest\"\n"
				 "name = \"Chest\"\n"
				 "category = \"decoration\"\n"
				 "[[vendors]]\n"
				 "id = \"robin\"\n"
				 "name = \"Robin\"\n"
				 "sells = [\"chest\"]\n"
				 "[[vendors]]\n"
				 "id = \"robin\"\n"
				 "name = \"Robin\"\n"
				 "sells = [\"chest\"]\n" };
	TomlGameDataLoader loader;

	EXPECT_THROW((void)loader.load(file.path()), ConfigError);
}

// Comprueba que se rechacen sets del centro comunitario con requisitos o
// recompensas inválidas.
TEST(TomlGameDataLoaderTest, RejectsMalformedCommunitySets)
{
	const std::string items = "version = 1\n"
				  "[[items]]\n"
				  "id = \"strawberry\"\n"
				  "name = \"Strawberry\"\n"
				  "category = \"crop\"\n";

	const auto rejects = [](const std::string &filename,
				const std::string &contents) {
		const TempGameData file{ filename, contents };
		TomlGameDataLoader loader;
		EXPECT_THROW((void)loader.load(file.path()), ConfigError);
	};

	rejects("sv_community_bad_kind.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"teleport\"\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n");

	rejects("sv_community_missing_reward.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"item\"\n"
			"itemId = \"strawberry\"\n"
			"quantity = 1\n");

	rejects("sv_community_empty_requirements.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n");

	rejects("sv_community_unknown_item.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"item\"\n"
			"itemId = \"missing\"\n"
			"quantity = 1\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n");

	rejects("sv_community_bad_quality.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"item\"\n"
			"itemId = \"strawberry\"\n"
			"quantity = 1\n"
			"minQuality = \"legendary\"\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n");

	rejects("sv_community_bad_condition.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"kill\"\n"
			"enemyId = \"skeleton\"\n"
			"quantity = 1\n"
			"condition = \"same_room\"\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n");

	rejects("sv_community_bad_seed_reward.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"item\"\n"
			"itemId = \"strawberry\"\n"
			"quantity = 1\n"
			"[community_sets.reward]\n"
			"kind = \"seeds\"\n"
			"seedsEach = 5\n"
			"seeds = [\"missing_seed\"]\n");

	rejects("sv_community_bad_market_reward.toml",
		items + "[[community_sets]]\n"
			"id = \"bad\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"donate_gold\"\n"
			"amount = 10\n"
			"[community_sets.reward]\n"
			"kind = \"market_bonus\"\n"
			"nextDayDiscount = 1.0\n"
			"nextDaySellBonus = 2.0\n");

	rejects("sv_community_duplicated_set.toml",
		items + "[[community_sets]]\n"
			"id = \"same\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"donate_gold\"\n"
			"amount = 10\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 10\n"
			"[[community_sets]]\n"
			"id = \"same\"\n"
			"[[community_sets.requirements]]\n"
			"kind = \"donate_gold\"\n"
			"amount = 20\n"
			"[community_sets.reward]\n"
			"kind = \"gold\"\n"
			"amount = 20\n");
}
