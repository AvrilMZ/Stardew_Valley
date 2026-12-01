#include "animal_registry.h"

#include <utility>

namespace application::animal
{
using domain::animal::AnimalDefinition;
using domain::config::GameConfig;

AnimalRegistry::AnimalRegistry(std::vector<AnimalDefinition> animals,
			       const item::ItemRegistry &,
			       const GameConfig &config)
{
	animals_.reserve(animals.size());

	for (AnimalDefinition &animal : animals) {
		const core::AnimalId species = animal.species;
		const core::ItemId item_id{ species.value() };

		const auto &stats = config.animals.at(species.value());
		animal.move_speed_tiles_per_second =
			stats.move_speed_tiles_per_second;
		animal.pause_min_seconds = stats.pause_min_seconds;
		animal.pause_max_seconds = stats.pause_max_seconds;

		index_by_species_.emplace(species, animals_.size());
		animals_.push_back(std::move(animal));
	}
}

const AnimalDefinition *
AnimalRegistry::find(const core::AnimalId &id) const noexcept
{
	const auto found = index_by_species_.find(id);
	if (found == index_by_species_.end()) {
		return nullptr;
	}
	return &animals_[found->second];
}

const std::vector<AnimalDefinition> &AnimalRegistry::all() const noexcept
{
	return animals_;
}

std::size_t AnimalRegistry::size() const noexcept
{
	return animals_.size();
}
} // namespace application::animal
