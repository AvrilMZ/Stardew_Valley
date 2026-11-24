//
// Casos de uso de los animales de granja.
//

#include "animal_service.h"

#include <algorithm>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <utility>

#include "common/quality.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"

namespace application::animal
{
constexpr std::uint32_t MAX_QUANTITY =
	std::numeric_limits<std::uint16_t>::max();

std::uint16_t
AnimalService::clamp_quantity(const std::uint32_t quantity) const noexcept
{
	return static_cast<std::uint16_t>(std::min(quantity, MAX_QUANTITY));
}

AnimalService::AnimalService(player::PlayerManager &players,
			     domain::world::World &world,
			     const item::ItemRegistry &items,
			     const AnimalRegistry &registry)
	: players_(players)
	, world_(&world)
	, items_(items)
	, registry_(registry)
	, rng_(std::random_device{}())
	, movement_(rng_)
{
}

AnimalGrantResult AnimalService::add(const core::AnimalId &animal_id,
				     const std::uint16_t quantity)
{
	if (!can_grant(quantity)) {
		return { .granted = 0, .rejected = quantity };
	}

	// Verifico existencia del animal en el registro.
	const domain::animal::AnimalDefinition *definition =
		registry_.find(animal_id);
	if (definition == nullptr) {
		return { .granted = 0, .rejected = quantity };
	}

	// Cantidad maxima que puedo agregar.
	const std::uint16_t available = available_capacity(animal_id);
	const std::uint16_t granted = std::min(quantity, available);

	// Calculo que tiles estan disponible para el spawn del animal.
	const std::vector<FarmSpawnCandidate> spawn_points =
		collect_farm_spawn_candidates();

	animals_.reserve(animals_.size() + granted);
	for (std::uint16_t index = 0; index < granted; ++index) {
		domain::animal::Animal animal{ *definition };
		assign_random_position(animal, spawn_points);
		animals_.push_back(std::move(animal));
	}

	return AnimalGrantResult{
		.granted = granted,
		.rejected = static_cast<std::uint16_t>(quantity - granted),
	};
}

bool AnimalService::can_grant(const std::uint16_t quantity) const noexcept
{
	return quantity != 0;
}

std::uint16_t
AnimalService::available_capacity(const core::AnimalId &animal_id) const
{
	const std::uint16_t current = count(animal_id);
	const std::uint16_t cap = capacity(animal_id);

	if (current >= cap) {
		return 0;
	}
	return static_cast<std::uint16_t>(cap - current);
}

std::vector<AnimalService::FarmSpawnCandidate>
AnimalService::collect_farm_spawn_candidates() const
{
	std::vector<FarmSpawnCandidate> candidates;

	if (world_ == nullptr) {
		return candidates;
	}

	for (domain::world::Map *map : world_->all_maps()) {
		if (map == nullptr ||
		    map->get_type() != domain::world::MapType::Farm) {
			continue;
		}

		// Guardo todos los tiles transitables como posibles puntos de spawn.
		for (int y = 0; y < map->get_height(); ++y) {
			for (int x = 0; x < map->get_width(); ++x) {
				const math::Coordinate coord{ x, y };
				if (map->is_walkable(coord)) {
					candidates.push_back({ map, coord });
				}
			}
		}

		// Uso el primer mapa de granja que tenga al menos un tile transitable.
		if (!candidates.empty()) {
			return candidates;
		}
	}

	return candidates;
}

void AnimalService::assign_random_position(
	// cppcheck-suppress constParameter
	domain::animal::Animal &animal,
	const std::vector<FarmSpawnCandidate> &candidates)
{
	if (candidates.empty()) {
		return;
	}

	const std::size_t choice = rng_() % candidates.size();
	const FarmSpawnCandidate &spawn = candidates[choice];

	animal.set_position(
		{ .map_id = spawn.map->get_id(), .coordinate = spawn.coord });
}

std::uint16_t AnimalService::remove(const core::AnimalId &animal_id,
				    const std::uint16_t quantity)
{
	if (quantity == 0) {
		return 0;
	}

	std::uint16_t remaining = quantity;
	const auto new_end =
		std::ranges::remove_if(animals_, [&animal_id, &remaining](
							 const auto &animal) {
			if (remaining == 0 ||
			    animal.get_species() != animal_id) {
				return false;
			}
			--remaining;
			return true;
		}).begin();
	animals_.erase(new_end, animals_.end());

	return static_cast<std::uint16_t>(quantity - remaining);
}

std::uint16_t
AnimalService::count(const core::AnimalId &animal_id) const noexcept
{
	std::uint32_t total = 0;
	for (const domain::animal::Animal &animal : animals_) {
		if (animal.get_species() == animal_id) {
			// cppcheck-suppress useStlAlgorithm
			++total;
		}
	}
	return clamp_quantity(total);
}

std::uint16_t
AnimalService::capacity(const core::AnimalId &animal_id) const noexcept
{
	const domain::animal::AnimalDefinition *definition =
		registry_.find(animal_id);
	if (definition == nullptr) {
		return 0;
	}
	return clamp_quantity(definition->max_per_farm);
}

bool AnimalService::defines(const core::AnimalId &animal_id) const noexcept
{
	return registry_.find(animal_id) != nullptr;
}

std::vector<AnimalDayNotice> AnimalService::advance_day()
{
	for (domain::animal::Animal &animal : animals_) {
		(void)animal.advance_day();
	}

	std::vector<AnimalDayNotice> result = build_day_notices(animals_);
	std::ranges::sort(result, [](const AnimalDayNotice &left,
				     const AnimalDayNotice &right) {
		return left.animal_id.value() < right.animal_id.value();
	});
	return result;
}

std::vector<AnimalDayNotice> AnimalService::build_day_notices(
	const std::vector<domain::animal::Animal> &owned) const
{
	std::map<std::string, AnimalDayNotice> notices;

	for (const domain::animal::Animal &animal : owned) {
		if (!animal.is_ready_to_milk()) {
			continue;
		}

		AnimalDayNotice &notice = notices[animal.get_species().value()];
		notice.animal_id = animal.get_species();
		notice.product_id = animal.get_product_id();
		++notice.ready_count;
		notice.pending_count += animal.pending_products();
	}

	std::vector<AnimalDayNotice> filtered;
	filtered.reserve(notices.size());
	for (const auto &entry : notices) {
		filtered.push_back(entry.second);
	}
	return filtered;
}

MilkResult AnimalService::milk_ready(domain::player::Player &player)
{
	MilkResult result;

	for (domain::animal::Animal &animal : animals_) {
		if (animal.is_ready_to_milk()) {
			milk_animal(player, animal, result);
		}
	}

	return result;
}

void AnimalService::milk_animal(domain::player::Player &player,
				domain::animal::Animal &animal,
				MilkResult &result) const
{
	const domain::item::Item *product =
		items_.find(animal.get_product_id());
	if (product == nullptr) {
		++result.pending_ready;
		return;
	}

	// Se recogen todos los productos acumulados, limitados por el
	// espacio libre del inventario. El excedente queda en el animal.
	const std::uint32_t available = animal.pending_products();
	const std::uint16_t requested =
		clamp_quantity(std::min(available, MAX_QUANTITY));
	const domain::item::ItemStack probe{ .id = animal.get_product_id(),
					     .quantity = requested,
					     .quality = Quality::BASE };
	const std::uint16_t space = player.get_inventory().free_space_for(
		probe, product->max_stack);
	if (space == 0) {
		++result.pending_ready;
		return;
	}

	const domain::animal::MilkYield yield = animal.milk(space);
	if (yield.quantity == 0) {
		return;
	}

	const domain::item::ItemStack stack{
		.id = yield.product_id,
		.quantity = static_cast<std::uint16_t>(yield.quantity),
		.quality = Quality::BASE
	};
	const std::uint16_t remaining =
		player.get_inventory().add(stack, product->max_stack);
	if (remaining != 0) {
		++result.pending_ready;
		return;
	}

	result.product_id = yield.product_id;
	result.collected = clamp_quantity(result.collected + yield.quantity);
	if (yield.quantity < available) {
		++result.pending_ready;
	}
}

bool AnimalService::has_ready_animals() const noexcept
{
	for (const domain::animal::Animal &animal : animals_) {
		// cppcheck-suppress useStlAlgorithm
		if (animal.is_ready_to_milk()) {
			return true;
		}
	}
	return false;
}

const std::vector<domain::animal::Animal> &
AnimalService::animals() const noexcept
{
	return animals_;
}

void AnimalService::care_all()
{
	for (domain::player::Player *player : players_.all()) {
		if (player != nullptr) {
			(void)milk_ready(*player);
		}
	}
}

void AnimalService::update(const std::chrono::duration<double> dt)
{
	if (world_ == nullptr) {
		return;
	}
	update(*world_, dt);
}

void AnimalService::update(domain::world::World &world,
			   const std::chrono::duration<double> dt)
{
	movement_.update(animals_, world, dt);
}

std::vector<const domain::animal::Animal *>
AnimalService::in_map(const core::MapId map_id) const
{
	std::vector<const domain::animal::Animal *> all_animals;
	for (const domain::animal::Animal &animal : animals_) {
		if (animal.get_position().map_id == map_id) {
			all_animals.push_back(&animal);
		}
	}
	return all_animals;
}
} // namespace application::animal
