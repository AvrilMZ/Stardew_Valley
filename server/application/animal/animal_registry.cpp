//
// Catálogo de animales declarados en el contenido del juego.
//

#include "animal_registry.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "server/domain/item/item.h"

namespace application::animal
{
AnimalRegistry::AnimalRegistry(
	std::vector<domain::animal::AnimalDefinition> animals,
	const item::ItemRegistry &items,
	const domain::config::GameConfig *config)
{
	animals_.reserve(animals.size());

	for (domain::animal::AnimalDefinition &animal : animals) {
		if (animal.species.value().empty()) {
			throw std::invalid_argument(
				"Un animal no puede tener especie vacía");
		}

		const core::AnimalId species = animal.species;
		if (index_by_species_.contains(species)) {
			throw std::invalid_argument("El animal '" +
						    species.value() +
						    "' está duplicado");
		}

		const core::ItemId item_id{ species.value() };
		const domain::item::Item *item = items.find(item_id);
		if (item == nullptr) {
			throw std::invalid_argument(
				"El animal '" + species.value() +
				"' no tiene un item asociado");
		}
		if (item->category != domain::item::ItemCategory::Animal) {
			throw std::invalid_argument(
				"El item del animal '" + species.value() +
				"' no es de categoría animal");
		}

		const domain::item::Item *product =
			items.find(animal.product_id);
		if (product == nullptr) {
			throw std::invalid_argument(
				"El animal '" + species.value() +
				"' no tiene un producto válido");
		}
		if (product->category !=
		    domain::item::ItemCategory::AnimalProduct) {
			throw std::invalid_argument(
				"El producto del animal '" + species.value() +
				"' no es de categoría animal_product");
		}

		animal.max_per_farm = resolve_max_per_farm(animal, config);
		animal.production_days =
			resolve_production_days(animal, config);

		if (animal.move_speed_tiles_per_second <= 0.0 &&
		    config != nullptr) {
			const auto found =
				config->animals.find(animal.species.value());
			if (found != config->animals.end()) {
				animal.move_speed_tiles_per_second =
					found->second
						.move_speed_tiles_per_second;
			}
		}
		if (animal.move_speed_tiles_per_second <= 0.0) {
			animal.move_speed_tiles_per_second = 1.0;
		}

		if (animal.pause_min_seconds <= 0.0 && config != nullptr) {
			const auto found =
				config->animals.find(animal.species.value());
			if (found != config->animals.end()) {
				animal.pause_min_seconds =
					found->second.pause_min_seconds;
			}
		}
		if (animal.pause_min_seconds <= 0.0) {
			animal.pause_min_seconds = 1.0;
		}

		if (animal.pause_max_seconds <= 0.0 && config != nullptr) {
			const auto found =
				config->animals.find(animal.species.value());
			if (found != config->animals.end()) {
				animal.pause_max_seconds =
					found->second.pause_max_seconds;
			}
		}
		if (animal.pause_max_seconds < animal.pause_min_seconds) {
			animal.pause_max_seconds = animal.pause_min_seconds;
		}

		if (animal.max_per_farm == 0) {
			throw std::invalid_argument(
				"El animal '" + species.value() +
				"' debe tener max_per_farm mayor que cero");
		}
		if (animal.production_days == 0) {
			throw std::invalid_argument(
				"El animal '" + species.value() +
				"' debe tener production_days mayor que cero");
		}

		if (index_by_item_.contains(item_id)) {
			throw std::invalid_argument("El item del animal '" +
						    species.value() +
						    "' está duplicado");
		}
		if (index_by_product_.contains(animal.product_id)) {
			throw std::invalid_argument("El producto del animal '" +
						    species.value() +
						    "' está duplicado");
		}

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

std::uint32_t AnimalRegistry::resolve_max_per_farm(
	const domain::animal::AnimalDefinition &animal,
	const domain::config::GameConfig *config)
{
	if (animal.max_per_farm > 0) {
		return animal.max_per_farm;
	}
	if (config != nullptr) {
		const auto found = config->animals.find(animal.species.value());
		if (found != config->animals.end()) {
			return found->second.max_per_farm;
		}
	}
	return 0;
}

std::uint32_t AnimalRegistry::resolve_production_days(
	const domain::animal::AnimalDefinition &animal,
	const domain::config::GameConfig *config)
{
	if (animal.production_days > 0) {
		return animal.production_days;
	}
	if (config != nullptr) {
		const auto found = config->animals.find(animal.species.value());
		if (found != config->animals.end() &&
		    found->second.production_days > 0) {
			return found->second.production_days;
		}
	}
	return 1;
}
} // namespace application::animal