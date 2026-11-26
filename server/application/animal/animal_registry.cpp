//
// Catálogo de animales declarados en el contenido del juego.
//

#include "animal_registry.h"

#include <string>
#include <utility>

namespace application::animal
{
AnimalRegistry::AnimalRegistry(
	std::vector<domain::animal::AnimalDefinition> animals,
	const item::ItemRegistry &, const domain::config::GameConfig &config)
{
	animals_.reserve(animals.size());

	for (domain::animal::AnimalDefinition &animal : animals) {
		const core::AnimalId species = animal.species;
		const core::ItemId item_id{ species.value() };

		const auto &stats = config.animals.at(species.value());
		animal.move_speed_tiles_per_second =
			stats.move_speed_tiles_per_second;
		animal.pause_min_seconds = stats.pause_min_seconds;
		animal.pause_max_seconds = stats.pause_max_seconds;

		index_by_species_.emplace(species, animals_.size());
		index_by_item_.emplace(item_id, animals_.size());
		index_by_product_.emplace(animal.product_id, animals_.size());
		animals_.push_back(std::move(animal));
	}
}

const domain::animal::AnimalDefinition *
AnimalRegistry::find(const core::AnimalId &id) const noexcept
{
	const auto found = index_by_species_.find(id);
	if (found == index_by_species_.end()) {
		return nullptr;
	}
	return &animals_[found->second];
}

const domain::animal::AnimalDefinition *
AnimalRegistry::find_by_id(const std::string_view id) const noexcept
{
	return find(core::AnimalId{ std::string{ id } });
}

const domain::animal::AnimalDefinition *
AnimalRegistry::find_by_item(const core::ItemId &item_id) const noexcept
{
	const auto found = index_by_item_.find(item_id);
	if (found == index_by_item_.end()) {
		return nullptr;
	}
	return &animals_[found->second];
}

const domain::animal::AnimalDefinition *
AnimalRegistry::find_by_product(const core::ItemId &product_id) const noexcept
{
	const auto found = index_by_product_.find(product_id);
	if (found == index_by_product_.end()) {
		return nullptr;
	}
	return &animals_[found->second];
}

const std::vector<domain::animal::AnimalDefinition> &
AnimalRegistry::all() const noexcept
{
	return animals_;
}

std::size_t AnimalRegistry::size() const noexcept
{
	return animals_.size();
}
} // namespace application::animal
