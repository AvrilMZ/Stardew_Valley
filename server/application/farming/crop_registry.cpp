//
// Created by avril on 2/11/26.
//

#include "crop_registry.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace application::farming
{
void CropRegistry::validate_crop(const domain::farming::CropDefinition &crop,
				 const item::ItemRegistry &items)
{
	if (crop.id.empty()) {
		throw std::invalid_argument(
			"Un cultivo no puede tener ID vacío");
	}
	if (crop.seed_id.value().empty() || crop.product_id.value().empty()) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' debe declarar seedId y productId");
	}
	if (crop.growth_days <= 0) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' debe tener growthDays mayores que cero");
	}
	if (crop.waterings_per_day <= 0) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' debe tener wateringsPerDay mayores que cero");
	}
	if (crop.regrow_days < 0 || crop.regrow_yield < 0) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' no puede tener valores de rebrote negativos");
	}
	if (crop.regrow_days > 0 && crop.regrow_yield == 0) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' con rebrote debe declarar regrowYield");
	}
	if (crop.regrow_days == 0 && crop.regrow_yield != 0) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' declara regrowYield sin regrowDays");
	}

	const domain::item::Item *seed = items.find(crop.seed_id);
	if (seed == nullptr) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' referencia la semilla desconocida '" +
			crop.seed_id.value() + "'");
	}
	if (seed->category != domain::item::ItemCategory::Seed) {
		throw std::invalid_argument("El item '" + crop.seed_id.value() +
					    "' del cultivo '" + crop.id +
					    "' no es una semilla");
	}
	if (!seed->plant_id.has_value() || seed->plant_id->value() != crop.id) {
		throw std::invalid_argument(
			"La semilla '" + crop.seed_id.value() +
			"' no apunta al cultivo '" + crop.id + "'");
	}

	const domain::item::Item *product = items.find(crop.product_id);
	if (product == nullptr) {
		throw std::invalid_argument(
			"El cultivo '" + crop.id +
			"' referencia el producto desconocido '" +
			crop.product_id.value() + "'");
	}
	if (product->category != domain::item::ItemCategory::Crop) {
		throw std::invalid_argument(
			"El item '" + crop.product_id.value() +
			"' del cultivo '" + crop.id + "' no es un cultivo");
	}
}

CropRegistry::CropRegistry(std::vector<domain::farming::CropDefinition> crops,
			   const item::ItemRegistry &items)
{
	for (domain::farming::CropDefinition &crop : crops) {
		validate_crop(crop, items);

		if (crops_.contains(crop.id)) {
			throw std::invalid_argument(
				"ID de cultivo duplicado '" + crop.id + "'");
		}
		if (seed_to_crop_.contains(crop.seed_id)) {
			throw std::invalid_argument("Semilla duplicada '" +
						    crop.seed_id.value() + "'");
		}
		if (product_to_crop_.contains(crop.product_id)) {
			throw std::invalid_argument(
				"Producto de cultivo duplicado '" +
				crop.product_id.value() + "'");
		}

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
