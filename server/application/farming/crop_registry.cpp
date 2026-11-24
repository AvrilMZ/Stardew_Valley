//
// Created by avril on 2/11/26.
//

#include "crop_registry.h"

#include <string>
#include <utility>

namespace application::farming
{
CropRegistry::CropRegistry(std::vector<domain::farming::CropDefinition> crops,
			   const item::ItemRegistry &)
{
	for (domain::farming::CropDefinition &crop : crops) {
		const std::string id = crop.id;
		seed_to_crop_.emplace(crop.seed_id, id);
		product_to_crop_.emplace(crop.product_id, id);
		crops_.emplace(id, std::move(crop));
	}
}

const domain::farming::CropDefinition *
CropRegistry::find_by_id(const std::string_view id) const noexcept
{
	const auto it = crops_.find(std::string{ id });
	if (it == crops_.end()) {
		return nullptr;
	}
	return &it->second;
}

const domain::farming::CropDefinition *
CropRegistry::find_by_seed(const core::ItemId &seed_id) const noexcept
{
	const auto seed_it = seed_to_crop_.find(seed_id);
	if (seed_it == seed_to_crop_.end()) {
		return nullptr;
	}
	return find_by_id(seed_it->second);
}

const domain::farming::CropDefinition *
CropRegistry::find_by_product(const core::ItemId &product_id) const noexcept
{
	const auto product_it = product_to_crop_.find(product_id);
	if (product_it == product_to_crop_.end()) {
		return nullptr;
	}
	return find_by_id(product_it->second);
}

std::size_t CropRegistry::size() const noexcept
{
	return crops_.size();
}
} // namespace application::farming
