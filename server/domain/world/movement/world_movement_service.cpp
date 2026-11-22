#include "world_movement_service.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "common/config.h"

namespace domain::world
{
WorldMovementService::WorldMovementService(
	const double move_speed_tiles_per_second)
{
	if (!std::isfinite(move_speed_tiles_per_second) ||
	    move_speed_tiles_per_second <= 0.0) {
		throw std::invalid_argument(
			"La velocidad de movimiento debe ser mayor que cero");
	}
	seconds_per_tile_ = 1.0 / move_speed_tiles_per_second;
}

bool WorldMovementService::is_area_walkable(
	const core::MapId map_id, const math::Coordinate &units,
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps)
	const noexcept
{
	if (units.x < 0 || units.y < 0) {
		return false;
	}

	const auto found = maps.find(map_id);
	if (found == maps.end()) {
		return false;
	}

	const int first_x = units.x / UNITS_PER_TILE;
	const int first_y = units.y / UNITS_PER_TILE;
	const int last_x = (units.x + UNITS_PER_TILE - 1) / UNITS_PER_TILE;
	const int last_y = (units.y + UNITS_PER_TILE - 1) / UNITS_PER_TILE;

	for (int y = first_y; y <= last_y; ++y) {
		for (int x = first_x; x <= last_x; ++x) {
			if (!found->second->is_walkable(
				    math::Coordinate{ x, y })) {
				return false;
			}
		}
	}
	return true;
}

void WorldMovementService::reset(const core::PlayerId player_id)
{
	accumulators_[player_id] = 0.0;
}

void WorldMovementService::remove(const core::PlayerId player_id)
{
	accumulators_.erase(player_id);
}

void WorldMovementService::update(
	const std::chrono::duration<double> elapsed_time,
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		&players,
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps)
{
	const double elapsed_seconds = elapsed_time.count();
	if (elapsed_seconds <= 0.0) {
		return;
	}

	for (auto &[id, player_ptr] : players) {
		advance_player(*player_ptr, accumulators_[id], elapsed_seconds,
			       maps);
	}
}

void WorldMovementService::advance_player(
	player::Player &player, double &accumulator,
	const double elapsed_seconds,
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps)
{
	const MovementState &movement = player.get_movement();

	// Sin acción permitida se detiene y se descarta lo acumulado para no
	// afectar frames posteriores.
	if (!player.can_act() || !movement.is_moving) {
		player.set_moving(false);
		accumulator = 0.0;
		return;
	}

	const double units_per_second = UNITS_PER_TILE / seconds_per_tile_ *
					player.get_speed_multiplier();
	accumulator += elapsed_seconds * units_per_second;

	const math::Coordinate offset =
		core::DirectionUtils::offset(movement.direction);
	const core::MapId map_id = player.get_position().map_id;

	// Cada iteración consume exactamente 1 unidad (de tile).
	while (accumulator >= 1.0) {
		const math::Coordinate previous_tile =
			player.get_position().coordinate;

		if (!try_move_one_unit(player, offset, map_id, maps)) {
			// Bloqueado: se detiene y se descarta lo acumulado.
			player.set_moving(false);
			accumulator = 0.0;
			return;
		}

		accumulator -= 1.0;

		// Sólo tiene sentido buscar portal si el movimiento cruzó un tile entero.
		if (player.get_position().coordinate == previous_tile) {
			continue;
		}

		// Entro al portal => reinicio el contador ya que deje de moverme
		if (enter_portal_if_any(player, maps)) {
			player.set_moving(false);
			accumulator = 0.0;
			return;
		}
	}
}

bool WorldMovementService::try_move_one_unit(
	player::Player &player, const math::Coordinate &offset,
	const core::MapId map_id,
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps) const
{
	math::Coordinate next = player.get_units();
	next.x += offset.x;
	next.y += offset.y;

	if (!is_area_walkable(map_id, next, maps)) {
		return false;
	}

	player.set_units(next);
	return true;
}

bool WorldMovementService::enter_portal_if_any(
	player::Player &player,
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps) const
{
	const MapPosition position = player.get_position();

	const auto map_found = maps.find(position.map_id);
	if (map_found == maps.end()) {
		return false;
	}

	const std::optional<MapPosition> target =
		map_found->second->portal_at(position.coordinate);
	if (!target.has_value()) {
		return false;
	}

	// Ignoramos portales cuyo destino apunte a un mapa inexistente.
	if (maps.find(target->map_id) == maps.end()) {
		return false;
	}

	player.set_position(*target);
	return true;
}
} // namespace domain::world
