//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_ITEM_REGISTRY_H
#define STARDEW_VALLEY_ITEM_REGISTRY_H

#include <cstddef>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/core/types.h"
#include "server/domain/item/item.h"

namespace application::item
{
class ItemRegistry final {
    public:
	ItemRegistry() = default;

	/**
	 * @throws std::invalid_argument si hay IDs duplicados o vacíos, nombres
	 * vacíos o stack máximo inválido.
	 */
	explicit ItemRegistry(std::vector<domain::item::Item> items);

	[[nodiscard]] const domain::item::Item *
	find(const core::ItemId &id) const noexcept;

	[[nodiscard]] const domain::item::Item *
	find_by_name(std::string_view name) const noexcept;

	[[nodiscard]] std::size_t size() const noexcept;

	ItemRegistry(const ItemRegistry &) = delete;
	ItemRegistry &operator=(const ItemRegistry &) = delete;

    private:
	std::unordered_map<core::ItemId, domain::item::Item> items_;
};
} // namespace application::item

#endif //STARDEW_VALLEY_ITEM_REGISTRY_H
