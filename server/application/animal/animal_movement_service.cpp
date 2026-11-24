#include "animal_movement_service.h"

#include <algorithm>

#include "common/config.h"

namespace application::animal
{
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

	domain::world::Map *farm = find_farm_map(world);
	if (farm == nullptr) {
		return;
	}

	for (domain::animal::Animal &animal : animals) {
		advance_animal(animal, *farm, world, seconds);
	}
}

domain::world::Map *
AnimalMovementService::find_farm_map(domain::world::World &world) const
{
	for (domain::world::Map *map : world.all_maps()) {
		if (map != nullptr &&
		    map->get_type() == domain::world::MapType::Farm) {
			return map;
		}
	}
	return nullptr;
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
	const domain::animal::Animal &animal) const
{
	const math::Coordinate units = animal.get_units();
	return units.x % UNITS_PER_TILE == 0 && units.y % UNITS_PER_TILE == 0;
}

bool AnimalMovementService::try_move_one_unit(domain::animal::Animal &animal,
					      const domain::world::Map &farm,
					      const domain::world::World &world)
{
	const math::Coordinate units = animal.get_units();
	const auto offset =
		core::DirectionUtils::offset(animal.get_direction());
	const math::Coordinate next{ units.x + offset.x, units.y + offset.y };
	if (next.x < 0 || next.y < 0) {
		return false;
	}

	const math::Coordinate next_tile{ next.x / UNITS_PER_TILE,
					  next.y / UNITS_PER_TILE };
	if (!farm.in_bounds(next_tile) || !farm.is_walkable(next_tile)) {
		return false;
	}

	const domain::world::MapPosition next_position{
		farm.get_id(), domain::world::MovableEntity::tile_of(next)
	};
	if (world.is_occupied(animal, next_position)) {
		return false;
	}

	animal.set_units(next);
	animal.set_moving(true);
	return true;
}

void AnimalMovementService::advance_animal(domain::animal::Animal &animal,
					   const domain::world::Map &farm,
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
		if (is_at_tile_start(animal)) {
			if (try_pause_at_tile_start(animal)) {
				animal.set_move_accumulator(0.0);
				return;
			}
			animal.set_direction(
				static_cast<core::Direction>(rng_() % 4));
		}

		if (!try_move_one_unit(animal, farm, world)) {
			animal.set_moving(false);
			animal.set_move_accumulator(0.0);
			return;
		}

		accumulator -= 1.0;
		animal.set_move_accumulator(accumulator);
		++steps;
	}
}
} // namespace application::animal
