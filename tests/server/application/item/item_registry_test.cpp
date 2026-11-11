#include "server/application/item/item_registry.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

using application::item::ItemRegistry;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId POTATO{ "potato" };
const core::ItemId HOE{ "hoe" };
} // namespace

// Comprueba que el registro permite buscar artículos tanto por identificador como por nombre.
TEST(ItemRegistryTest, FindsItemsByIdAndName)
{
	const ItemRegistry registry{ std::vector<Item>{
		{ POTATO, "Potato", ItemCategory::Crop, 50, false, false },
		{ HOE, "Hoe", ItemCategory::Tool, 1, true, false },
	} };

	ASSERT_EQ(registry.size(), 2U);

	const auto *potato = registry.find(POTATO);
	ASSERT_NE(potato, nullptr);
	EXPECT_EQ(potato->name, "Potato");
	EXPECT_EQ(potato->category, ItemCategory::Crop);

	const auto *hoe = registry.find_by_name("Hoe");
	ASSERT_NE(hoe, nullptr);
	EXPECT_EQ(hoe->id, HOE);

	EXPECT_EQ(registry.find(core::ItemId{ "missing" }), nullptr);
	EXPECT_EQ(registry.find_by_name("Missing"), nullptr);
}

// Comprueba que el registro rechaza definiciones incompletas o inconsistentes.
TEST(ItemRegistryTest, RejectsInvalidDefinitions)
{
	EXPECT_THROW((ItemRegistry{ std::vector<Item>{
			     { core::ItemId{}, "No ID", ItemCategory::Misc, 1 },
		     } }),
		     std::invalid_argument);

	EXPECT_THROW((ItemRegistry{ std::vector<Item>{
			     { POTATO, "", ItemCategory::Crop, 50 },
		     } }),
		     std::invalid_argument);

	EXPECT_THROW((ItemRegistry{ std::vector<Item>{
			     { POTATO, "Potato", ItemCategory::Crop, 0 },
		     } }),
		     std::invalid_argument);

	EXPECT_THROW((ItemRegistry{ std::vector<Item>{
			     { POTATO, "Potato", ItemCategory::Crop, 51 },
		     } }),
		     std::invalid_argument);
}

// Comprueba que no se puedan registrar dos artículos con el mismo identificador.
TEST(ItemRegistryTest, RejectsDuplicatedIds)
{
	EXPECT_THROW((ItemRegistry{ std::vector<Item>{
			     { POTATO, "Potato", ItemCategory::Crop, 50 },
			     { POTATO, "Other Potato", ItemCategory::Crop, 50 },
		     } }),
		     std::invalid_argument);
}
