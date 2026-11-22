//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_ITEM_H
#define STARDEW_VALLEY_ITEM_H

#include <optional>
#include <string>

#include "common/quality.h"
#include "server/core/types.h"

namespace domain::item
{
inline constexpr std::uint16_t MAX_STACK_SIZE = 50;

enum class ItemCategory : std::uint8_t {
	Tool,
	Weapon,
	Seed,
	Crop,
	Material,
	AnimalProduct,
	Animal,
	Decoration,
	Misc,
};

struct Item {
	core::ItemId id{};
	std::string name;
	ItemCategory category{ ItemCategory::Misc };
	std::uint16_t max_stack{ MAX_STACK_SIZE };
	bool usable{ false };
	bool consumable{ false };
	bool sellable{ true };
	bool discardable{ true };

	/**
	 * @brief Item que crece a partir de una semilla.
	 */
	std::optional<core::ItemId> plant_id{};

	/**
	 * @brief Tipo de herramienta, por ejemplo "hoe" o "watering_can".
	 */
	std::optional<std::string> tool_kind{};

	[[nodiscard]] bool is_tool() const noexcept
	{
		return category == ItemCategory::Tool;
	}

	[[nodiscard]] bool is_sellable() const noexcept
	{
		return sellable && !is_tool();
	}

	[[nodiscard]] bool is_discardable() const noexcept
	{
		return discardable && !is_tool();
	}

	[[nodiscard]] bool is_giftable() const noexcept
	{
		return !is_tool() && id != core::ItemId{ "bed" };
	}

	[[nodiscard]] bool is_stackable() const noexcept
	{
		return max_stack > 1;
	}
};

struct ItemStack {
	core::ItemId id{};
	std::uint16_t quantity{ 0 };
	Quality quality{ Quality::BASE };

	[[nodiscard]] bool empty() const noexcept
	{
		return quantity == 0;
	}

	friend bool operator==(const ItemStack &, const ItemStack &) = default;
};
} // namespace domain::item

#endif //STARDEW_VALLEY_ITEM_H
