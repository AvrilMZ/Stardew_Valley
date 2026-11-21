//
// Instancia de un animal de granja.
//

#include "animal.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace domain::animal
{
Animal::Animal(AnimalDefinition definition)
	: MovableEntity()
	, definition_(std::move(definition))
{
	if (definition_.production_days == 0) {
		throw std::invalid_argument(
			"Los días de producción deben ser mayores que cero");
	}
}

Animal::Animal(AnimalDefinition definition, const world::MapPosition position)
	: MovableEntity(position)
	, definition_(std::move(definition))
{
	if (definition_.production_days == 0) {
		throw std::invalid_argument(
			"Los días de producción deben ser mayores que cero");
	}
}

const AnimalDefinition &Animal::get_definition() const noexcept
{
	return definition_;
}

core::AnimalId Animal::get_species() const noexcept
{
	return definition_.species;
}

core::ItemId Animal::get_product_id() const noexcept
{
	return definition_.product_id;
}

bool Animal::requires_interaction() const noexcept
{
	return definition_.requires_interaction;
}

std::uint32_t Animal::get_production_days() const noexcept
{
	return definition_.production_days;
}

std::uint32_t Animal::get_days_since_production() const noexcept
{
	return days_since_production_;
}

std::uint32_t Animal::days_until_ready() const noexcept
{
	if (ready_to_milk_) {
		return 0;
	}
	return definition_.production_days - days_since_production_;
}

bool Animal::is_ready_to_milk() const noexcept
{
	return definition_.requires_interaction && ready_to_milk_;
}

std::uint32_t Animal::pending_products() const noexcept
{
	return pending_products_;
}

bool Animal::advance_day() noexcept
{
	if (definition_.requires_interaction) {
		if (ready_to_milk_) {
			return false;
		}

		if (days_since_production_ < definition_.production_days) {
			++days_since_production_;
		}

		if (days_since_production_ >= definition_.production_days) {
			ready_to_milk_ = true;
			return true;
		}
		return false;
	}

	if (days_since_production_ < definition_.production_days) {
		++days_since_production_;
	}

	if (days_since_production_ >= definition_.production_days) {
		++pending_products_;
		days_since_production_ = 0;
		return true;
	}
	return false;
}

std::optional<core::ItemId> Animal::milk() noexcept
{
	if (!definition_.requires_interaction || !ready_to_milk_) {
		return std::nullopt;
	}

	ready_to_milk_ = false;
	days_since_production_ = 0;
	return definition_.product_id;
}

std::uint32_t
Animal::take_pending_products(const std::uint32_t quantity) noexcept
{
	const std::uint32_t taken = std::min(quantity, pending_products_);
	pending_products_ -= taken;
	return taken;
}

double Animal::get_move_accumulator() const noexcept
{
	return move_accumulator_;
}

void Animal::set_move_accumulator(const double value) noexcept
{
	move_accumulator_ = value;
}

double Animal::get_pause_remaining() const noexcept
{
	return pause_remaining_;
}

void Animal::set_pause_remaining(const double value) noexcept
{
	pause_remaining_ = value;
}
} // namespace domain::animal