//
// Created by avril on 28/10/26.
//

#include "item_registry.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace application::item
{
ItemRegistry::ItemRegistry(std::vector<domain::item::Item> items)
{
	for (domain::item::Item &item : items) {
		if (item.id.value().empty()) {
			throw std::invalid_argument(
				"Un item no puede tener ID vacío");
		}
		if (item.name.empty()) {
			throw std::invalid_argument(
				"Un item no puede tener nombre vacío");
		}
		if (item.max_stack == 0 ||
		    item.max_stack > domain::item::MAX_STACK_SIZE) {
			throw std::invalid_argument(
				"El stack máximo de un item debe estar entre 1 y " +
				std::to_string(domain::item::MAX_STACK_SIZE));
		}
		if (items_.contains(item.id)) {
			throw std::invalid_argument(
				"ID de item duplicado en el registro");
		}

		items_.emplace(item.id, std::move(item));
	}
}

const domain::item::Item *
ItemRegistry::find(const core::ItemId &id) const noexcept
{
	const std::unordered_map<core::ItemId, domain::item::Item>::const_iterator it =
		items_.find(id);
	if (it == items_.end()) {
		return nullptr;
	}
	return &it->second;
}

const domain::item::Item *
ItemRegistry::find_by_name(const std::string_view name) const noexcept
{
	for (const std::unordered_map<
		     core::ItemId,
		     domain::item::Item>::value_type &entry :
	     items_) {
		if (entry.second.name == name) {
			return &entry.second;
		}
	}
	return nullptr;
}

std::size_t ItemRegistry::size() const noexcept
{
	return items_.size();
}
} // namespace application::item
