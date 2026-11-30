#include "animal_movement_service.h"

#include <algorithm>
#include <array>

#include "common/config.h"
#include "../../domain/world/map/tile_units.h"

namespace application::animal
{
using domain::world::TileUnits;
namespace
{
constexpr std::array<core::Direction, 4> ALL_DIRECTIONS{
	core::Direction::North, core::Direction::South, core::Direction::East,
	core::Direction::West
};
} // namespace

AnimalMovementService::AnimalMovementService(std::mt19937 &rng) noexcept
	: rng_(rng)
{
}

void AnimalMovementService::update(std::vector<domain::animal::Animal> &animals,
				   domain::world::World &world,
				   const std::chrono::duration<double> dt)
{
	const double seconds = dt.count();
	if (seconds <= 0.0) {
		return;
	}

	for (domain::animal::Animal &animal : animals) {
		advance_animal(animal, world, seconds);
	}
}

bool AnimalMovementService::consume_pause(domain::animal::Animal &animal,
					  const double seconds)
{
	double pause = animal.get_pause_remaining();
	if (pause <= 0.0) {
		return false;
	}

	pause = std::max(0.0, pause - seconds);
	animal.set_pause_remaining(pause);
	animal.set_moving(false);
	return pause > 0.0;
}

bool AnimalMovementService::try_pause_at_tile_start(
	domain::animal::Animal &animal)
{
	if (rng_() % 100 >= 35) {
		return false;
	}

	const auto &def = animal.get_definition();
	const double min_pause = def.pause_min_seconds;
	const double max_pause = def.pause_max_seconds;
	const double range = std::max(0.0, max_pause - min_pause);

	double random_pause = min_pause;
	if (range > 0.0) {
		random_pause +=
			static_cast<double>(rng_() % 1000) / 1000.0 * range;
	}

	animal.set_pause_remaining(random_pause);
	animal.set_moving(false);
	return true;
}

bool AnimalMovementService::is_at_tile_start(
	const math::Coordinate &units) noexcept
{
	return TileUnits::at_start(units);
}

bool AnimalMovementService::pick_direction_at_tile_start(
	domain::animal::Animal &animal, const domain::world::World &world,
	const math::Coordinate &units)
{
	const std::size_t start = rng_() % ALL_DIRECTIONS.size();
	for (std::size_t i = 0; i < ALL_DIRECTIONS.size(); ++i) {
		const core::Direction candidate =
			ALL_DIRECTIONS[(start + i) % ALL_DIRECTIONS.size()];
		const math::Coordinate offset =
			core::DirectionUtils::offset(candidate);
		const math::Coordinate next{ units.x + offset.x,
					     units.y + offset.y };
		if (next.x < 0 || next.y < 0) {
			continue;
		}

		if (!world.can_occupy(animal, next)) {
			continue;
		}

		animal.set_direction(candidate);
		return true;
	}
	return false;
}

bool AnimalMovementService::try_step(domain::animal::Animal &animal,
				     const domain::world::World &world,
				     const math::Coordinate &units,
				     const core::Direction direction)
{
	const math::Coordinate offset = core::DirectionUtils::offset(direction);
	const math::Coordinate next{ units.x + offset.x, units.y + offset.y };
	if (next.x < 0 || next.y < 0) {
		return false;
	}

	if (!world.can_occupy(animal, next)) {
		return false;
	}

	animal.set_units(next);
	animal.set_moving(true);
	return true;
}

bool AnimalMovementService::try_reverse_to_tile_start(
	domain::animal::Animal &animal, const domain::world::World &world,
	const math::Coordinate &units)
{
	const core::Direction reverse =
		core::DirectionUtils::opposite(animal.get_direction());
	const math::Coordinate offset = core::DirectionUtils::offset(reverse);
	const math::Coordinate next{ units.x + offset.x, units.y + offset.y };
	if (next.x < 0 || next.y < 0) {
		return false;
	}

	if (!world.can_occupy(animal, next)) {
		return false;
	}

	animal.set_direction(reverse);
	animal.set_units(next);
	animal.set_moving(true);
	return true;
}

void AnimalMovementService::advance_animal(domain::animal::Animal &animal,
					   const domain::world::World &world,
					   const double seconds)
{
	const double speed =
		animal.get_definition().move_speed_tiles_per_second;
	if (speed <= 0.0) {
		animal.set_moving(false);
		return;
	}

	if (consume_pause(animal, seconds)) {
		return;
	}

	double accumulator = animal.get_move_accumulator() +
			     seconds * UNITS_PER_TILE * speed;
	animal.set_move_accumulator(accumulator);

	constexpr std::size_t MAX_STEPS = 64;
	std::size_t steps = 0;
	while (accumulator >= 1.0 && steps < MAX_STEPS) {
		const math::Coordinate units = animal.get_units();
		const bool at_tile_start = is_at_tile_start(units);

		if (at_tile_start) {
			if (try_pause_at_tile_start(animal)) {
				animal.set_move_accumulator(0.0);
				return;
			}
			if (!pick_direction_at_tile_start(animal, world,
							  units)) {
				animal.set_moving(false);
				animal.set_move_accumulator(0.0);
				return;
			}
		}

		if (try_step(animal, world, units, animal.get_direction())) {
			accumulator -= 1.0;
			animal.set_move_accumulator(accumulator);
			++steps;
			continue;
		}

		// Si el bloqueo aparece a mitad de tile, se retrocede al inicio
		// para elegir otra dirección.
		if (!at_tile_start &&
		    try_reverse_to_tile_start(animal, world, units)) {
			accumulator -= 1.0;
			animal.set_move_accumulator(accumulator);
			++steps;
			continue;
		}

		animal.set_moving(false);
		animal.set_move_accumulator(0.0);
		return;
	}
}
} // namespace application::animal
