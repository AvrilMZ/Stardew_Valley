//
// Casos de uso de los animales de granja.
//

#include "animal_service.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <utility>

#include "common/config.h"
#include "common/quality.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"

namespace application::animal
{
namespace
{
constexpr std::uint32_t MAX_QUANTITY =
	std::numeric_limits<std::uint16_t>::max();

std::uint16_t clamp_quantity(const std::uint32_t quantity) noexcept
{
	return static_cast<std::uint16_t>(std::min(quantity, MAX_QUANTITY));
}
} // namespace

AnimalService::AnimalService(player::PlayerManager &players,
			     domain::world::World &world,
			     const item::ItemRegistry &items,
			     const AnimalRegistry &registry,
			     const domain::config::GameConfig *config)
	: players_(players)
	, world_(&world)
	, items_(items)
	, registry_(registry)
	, config_(config)
	, rng_(std::random_device{}())
{
}

AnimalGrantResult AnimalService::add(const core::PlayerId player_id,
				     const core::AnimalId &animal_id,
				     const std::uint16_t quantity)
{
	if (!can_grant(player_id, quantity)) {
		return { .granted = 0, .rejected = quantity };
	}

	// Verifico existencia del animal en el registro.
	const domain::animal::AnimalDefinition *definition =
		registry_.find(animal_id);
	if (definition == nullptr) {
		return { .granted = 0, .rejected = quantity };
	}

	// Cantidad maxima que puedo agregar.
	const std::uint16_t available =
		available_capacity(player_id, animal_id);
	const std::uint16_t granted = std::min(quantity, available);

	// Calculo que tiles estan disponible para el spawn del animal.
	const std::vector<FarmSpawnCandidate> spawn_points =
		collect_farm_spawn_candidates();

	// Los agrego
	std::vector<domain::animal::Animal> &owned = animals_[player_id];
	owned.reserve(owned.size() + granted);

	for (std::uint16_t index = 0; index < granted; ++index) {
		domain::animal::Animal animal{ *definition };
		assign_random_position(animal, spawn_points);
		owned.push_back(std::move(animal));
	}

	return AnimalGrantResult{
		.granted = granted,
		.rejected = static_cast<std::uint16_t>(quantity - granted),
	};
}

bool AnimalService::can_grant(const core::PlayerId player_id,
			      const std::uint16_t quantity) const
{
	return quantity != 0 && players_.find(player_id) != nullptr;
}

std::uint16_t
AnimalService::available_capacity(const core::PlayerId player_id,
				  const core::AnimalId &animal_id) const
{
	const std::uint16_t current = count(player_id, animal_id);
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

std::uint16_t AnimalService::remove(const core::PlayerId player_id,
				    const core::AnimalId &animal_id,
				    const std::uint16_t quantity)
{
	if (quantity == 0) {
		return 0;
	}

	const auto found = animals_.find(player_id);
	if (found == animals_.end()) {
		return 0;
	}

	std::vector<domain::animal::Animal> &owned = found->second;
	std::uint16_t remaining = quantity;

	const auto new_end =
		std::ranges::remove_if(owned, [&animal_id,
					       &remaining](const auto &animal) {
			if (remaining == 0 ||
			    animal.get_species() != animal_id) {
				return false;
			}
			--remaining;
			return true;
		}).begin();
	owned.erase(new_end, owned.end());

	return static_cast<std::uint16_t>(quantity - remaining);
}

std::uint16_t
AnimalService::count(const core::PlayerId player_id,
		     const core::AnimalId &animal_id) const noexcept
{
	const auto found = animals_.find(player_id);
	if (found == animals_.end()) {
		return 0;
	}

	std::uint32_t total = 0;
	for (const domain::animal::Animal &animal : found->second) {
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
	std::vector<AnimalDayNotice> result;

	for (auto &[player_id, owned] : animals_) {
		// Avanzo el dia de cada animal
		for (domain::animal::Animal &animal : owned) {
			(void)animal.advance_day();
		}

		domain::player::Player *player = players_.find(player_id);
		if (player == nullptr) {
			continue;
		}

		// Agrupo los avisos por especie para este jugador.
		std::vector<AnimalDayNotice> player_notices =
			build_day_notices(player_id, *player, owned);

		result.insert(result.end(), player_notices.begin(),
			      player_notices.end());
	}

	// Ordeno por jugador y luego especie.
	std::ranges::sort(result, [](const AnimalDayNotice &left,
				     const AnimalDayNotice &right) {
		if (left.player_id != right.player_id) {
			return left.player_id < right.player_id;
		}
		return left.animal_id.value() < right.animal_id.value();
	});

	return result;
}

std::vector<AnimalDayNotice> AnimalService::build_day_notices(
	const core::PlayerId player_id, domain::player::Player &player,
	std::vector<domain::animal::Animal> &owned) const
{
	std::map<std::string, AnimalDayNotice> notices;

	for (domain::animal::Animal &animal : owned) {
		AnimalDayNotice &notice = notices[animal.get_species().value()];

		notice.player_id = player_id;
		notice.animal_id = animal.get_species();
		notice.product_id = animal.get_product_id();
		notice.requires_interaction = animal.requires_interaction();

		// El animal requiere interacción activa (vacas).
		// Reporto cuántos están "listos".
		if (animal.requires_interaction()) {
			if (animal.is_ready_to_milk()) {
				++notice.ready_count;
			}
			continue;
		}

		// El animal es de producción pasiva (gallinas).
		// Deben de haber productos pendientes para reportar.
		const std::uint32_t pending = animal.pending_products();
		if (pending == 0) {
			continue;
		}

		// Transfiero al inventario del jugador
		const std::uint32_t added =
			deposit_pending_products(player, animal);

		notice.produced_count += added;
		notice.pending_count += pending - added;
	}

	// Descarto avisos sin nada que reportar (animales si produccion o interaccion necesaria).
	std::vector<AnimalDayNotice> filtered;
	filtered.reserve(notices.size());
	// cppcheck-suppress unassignedVariable
	for (const auto &[species, notice] : notices) {
		(void)species;
		if (notice.ready_count == 0 && notice.produced_count == 0 &&
		    notice.pending_count == 0) {
			continue;
		}
		filtered.push_back(notice);
	}
	return filtered;
}

std::uint32_t
AnimalService::deposit_pending_products(domain::player::Player &player,
					domain::animal::Animal &animal) const
{
	const std::uint32_t pending = animal.pending_products();
	if (pending == 0) {
		return 0;
	}

	const domain::item::Item *product =
		items_.find(animal.get_product_id());
	if (product == nullptr) {
		return 0;
	}

	// Tope por operación de inventario; el excedente sigue pendiente.
	const std::uint32_t requested = std::min(pending, MAX_QUANTITY);

	const domain::item::ItemStack stack{
		.id = animal.get_product_id(),
		.quantity = static_cast<std::uint16_t>(requested),
		.quality = Quality::BASE
	};

	const std::uint16_t remaining =
		player.get_inventory().add(stack, product->max_stack);
	const std::uint32_t added = requested - remaining;

	// Sólo se descuenta del animal lo que realmente entró al inventario.
	(void)animal.take_pending_products(added);
	return added;
}

MilkResult AnimalService::milk_ready(const core::PlayerId player_id)
{
	MilkResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return result;
	}

	const auto found = animals_.find(player_id);
	if (found == animals_.end()) {
		return result;
	}

	for (domain::animal::Animal &animal : found->second) {
		if (!animal.is_ready_to_milk()) {
			continue;
		}

		const domain::item::Item *product =
			items_.find(animal.get_product_id());
		if (product == nullptr) {
			++result.pending_ready;
			continue;
		}

		const domain::item::ItemStack stack{
			.id = animal.get_product_id(),
			.quantity = 1,
			.quality = Quality::BASE
		};
		if (player->get_inventory().free_space_for(
			    stack, product->max_stack) < 1) {
			++result.pending_ready;
			continue;
		}

		const std::optional<core::ItemId> milked = animal.milk();
		if (!milked) {
			continue;
		}

		const std::uint16_t remaining =
			player->get_inventory().add(stack, product->max_stack);
		if (remaining != 0) {
			++result.pending_ready;
			continue;
		}

		result.product_id = *milked;
		++result.collected;
	}

	return result;
}

bool AnimalService::has_ready_animals(
	const core::PlayerId player_id) const noexcept
{
	const auto found = animals_.find(player_id);
	if (found == animals_.end()) {
		return false;
	}

	for (const auto &animal : found->second) {
		// cppcheck-suppress useStlAlgorithm
		if (animal.is_ready_to_milk())
			return true;
	}
	return false;
}

const std::vector<domain::animal::Animal> &
AnimalService::animals(const core::PlayerId player_id) const noexcept
{
	static const std::vector<domain::animal::Animal> EMPTY;
	const auto found = animals_.find(player_id);
	return found == animals_.end() ? EMPTY : found->second;
}

void AnimalService::care_all()
{
	for (const auto &[player_id, owned] : animals_) {
		(void)owned;
		(void)milk_ready(player_id);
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
	const double seconds = dt.count();
	if (seconds <= 0.0) {
		return;
	}

	domain::world::Map *farm = find_farm_map(world);
	if (farm == nullptr) {
		return;
	}

	// Avanzo el estado de cada animal.
	// cppcheck-suppress unassignedVariable
	for (auto &[player_id, owned] : animals_) {
		(void)player_id;
		for (domain::animal::Animal &animal : owned) {
			advance_animal(animal, *farm, seconds);
		}
	}
}

domain::world::Map *
AnimalService::find_farm_map(domain::world::World &world) const
{
	for (domain::world::Map *map : world.all_maps()) {
		if (map != nullptr &&
		    // cppcheck-suppress useStlAlgorithm
		    map->get_type() == domain::world::MapType::Farm) {
			return map;
		}
	}
	return nullptr;
}

bool AnimalService::consume_pause(domain::animal::Animal &animal,
				  const double seconds)
{
	double pause = animal.get_pause_remaining();
	if (pause <= 0.0) {
		return false;
	}

	// Consumimos la pausa; el animal no se considera en movimiento.
	pause = std::max(0.0, pause - seconds);
	animal.set_pause_remaining(pause);
	animal.set_moving(false);

	// Si aún le queda pausa, se salta el movimiento de este frame.
	return pause > 0.0;
}

// En inicio de tile, con 35% de probabilidad inicia una pausa.
// Devuelve true si entró en pausa; false si debe seguir moviéndose.
bool AnimalService::try_pause_at_tile_start(domain::animal::Animal &animal)
{
	if (rng_() % 100 >= 35) {
		return false;
	}

	const auto &def = animal.get_definition();
	const double min_pause = def.pause_min_seconds;
	const double max_pause = def.pause_max_seconds;
	const double range = std::max(0.0, max_pause - min_pause);

	// Si min == max, no gastamos una tirada de RNG adicional:
	// el comportamiento determinista es parte del contrato.
	double random_pause = min_pause;
	if (range > 0.0) {
		random_pause +=
			static_cast<double>(rng_() % 1000) / 1000.0 * range;
	}

	animal.set_pause_remaining(random_pause);
	animal.set_moving(false);
	return true;
}

bool AnimalService::is_at_tile_start(const domain::animal::Animal &animal) const
{
	const math::Coordinate units = animal.get_units();
	return units.x % UNITS_PER_TILE == 0 && units.y % UNITS_PER_TILE == 0;
}

bool AnimalService::try_move_one_unit(domain::animal::Animal &animal,
				      domain::world::Map &farm)
{
	const math::Coordinate units = animal.get_units();
	const auto offset =
		core::DirectionUtils::offset(animal.get_direction());
	const math::Coordinate next{ units.x + offset.x, units.y + offset.y };

	// Borde del espacio de coordenadas en unidades, no del mapa.
	if (next.x < 0 || next.y < 0) {
		return false;
	}

	const math::Coordinate next_tile{ next.x / UNITS_PER_TILE,
					  next.y / UNITS_PER_TILE };
	if (!farm.in_bounds(next_tile) || !farm.is_walkable(next_tile)) {
		return false;
	}

	animal.set_units(next);
	animal.set_moving(true);
	return true;
}

void AnimalService::advance_animal(domain::animal::Animal &animal,
				   domain::world::Map &farm,
				   const double seconds)
{
	const double speed =
		animal.get_definition().move_speed_tiles_per_second;

	// Animal inmóvil
	if (speed <= 0.0) {
		animal.set_moving(false);
		return;
	}

	// Si está pausando, sólo descuenta la pausa.
	if (consume_pause(animal, seconds)) {
		return;
	}

	// Acumulamos desplazamiento en unidades.
	double accumulator = animal.get_move_accumulator() +
			     seconds * UNITS_PER_TILE * speed;
	animal.set_move_accumulator(accumulator);

	constexpr std::size_t MAX_STEPS = 64; // Limito unidades avanzadas
	std::size_t steps = 0;

	while (accumulator >= 1.0 && steps < MAX_STEPS) {
		if (is_at_tile_start(animal)) {
			if (try_pause_at_tile_start(animal)) {
				// Se toma una pausa el animal.
				animal.set_move_accumulator(0.0);
				return;
			}
			animal.set_direction(
				static_cast<core::Direction>(rng_() % 4));
		}

		// Intento de avanzar una unidad en la dirección actual.
		if (!try_move_one_unit(animal, farm)) {
			animal.set_moving(false);
			animal.set_move_accumulator(0.0);
			return;
		}

		// Consumo 1 unidad del acumulador.
		accumulator -= 1.0;
		animal.set_move_accumulator(accumulator);
		++steps;
	}
}

std::vector<const domain::animal::Animal *>
AnimalService::in_map(const core::MapId map_id) const
{
	std::vector<const domain::animal::Animal *> all_animals;
	for (const auto &entry : animals_) {
		for (const domain::animal::Animal &animal : entry.second) {
			if (animal.get_position().map_id == map_id) {
				all_animals.push_back(&animal);
			}
		}
	}
	return all_animals;
}
} // namespace application::animal
