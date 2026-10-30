//
// Created by avril on 13/10/26.
//
#include "world.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace domain::world
{
World::World(const double move_speed_tiles_per_second)
{
	if (!std::isfinite(move_speed_tiles_per_second) ||
	    move_speed_tiles_per_second <= 0.0) {
		throw std::invalid_argument(
			"La velocidad de movimiento debe ser mayor que cero");
	}
	seconds_per_tile_ = 1.0 / move_speed_tiles_per_second;
}

void World::add_map(std::unique_ptr<Map> map)
{
	const auto id = map->get_id();
	maps_[id] = std::move(map);
}

const Map *World::find_map(const core::MapId id) const noexcept
{
	if (const auto it = maps_.find(id); it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

Map *World::find_map(const core::MapId id) noexcept
{
	if (const auto it = maps_.find(id); it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::size_t World::map_count() const noexcept
{
	return maps_.size();
}

bool World::is_walkable(const MapPosition &position) const noexcept
{
	const auto *map = find_map(position.map_id);
	if (!map) {
		return false;
	}
	const auto *tile = map->tile_at(position.coordinate);
	return tile != nullptr && tile->properties.walkable;
}

player::Player *World::add_player(const core::PlayerId id,
				  const std::string_view name)
{
	if (auto *existing = find_player(id)) {
		return existing;
	}

	const auto spawn = find_spawn_for(id);
	if (!spawn) {
		return nullptr;
	}

	auto new_player = std::make_unique<player::Player>(id, name, *spawn);
	auto *raw = new_player.get();
	players_[id] = std::move(new_player);
	move_accumulators_[id] = 0.0;
	return raw;
}

void World::remove_player(const core::PlayerId id)
{
	players_.erase(id);
	move_accumulators_.erase(id);
}

player::Player *World::find_player(const core::PlayerId id) noexcept
{
	if (const auto it = players_.find(id); it != players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

const player::Player *World::find_player(const core::PlayerId id) const noexcept
{
	if (const auto it = players_.find(id); it != players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::vector<player::Player *> World::all_players()
{
	std::vector<player::Player *> result;
	result.reserve(players_.size());
	for (const auto &entry : players_) {
		result.push_back(entry.second.get());
	}
	return result;
}

decoration::Bed *World::find_bed(const core::PlayerId id) noexcept
{
	for (auto &[map_id, map] : maps_) {
		if (auto *bed = map->find_bed(id)) {
			return bed;
		}
	}
	return nullptr;
}

const decoration::Bed *World::find_bed(const core::PlayerId id) const noexcept
{
	for (const auto &[map_id, map] : maps_) {
		if (const auto *bed = map->find_bed(id)) {
			return bed;
		}
	}
	return nullptr;
}

void World::update(const std::chrono::duration<double> dt)
{
	const double elapsed_seconds = dt.count();
	if (elapsed_seconds <= 0.0) {
		return;
	}

	for (auto &[id, player_ptr] : players_) {
		auto *current_player = player_ptr.get();
		auto &accumulator = move_accumulators_[id];
		const auto &movement = current_player->get_movement();

		// Si el jugador no puede actuar o no está en movimiento, se
		// detiene su desplazamiento y se reinicia el tiempo acumulado.
		if (!current_player->can_act() || !movement.is_moving) {
			current_player->set_moving(false);
			accumulator = 0.0;
			continue;
		}

		// A baja energía el jugador tarda el doble en recorrer cada tile.
		const double seconds_per_tile =
			seconds_per_tile_ /
			current_player->get_speed_multiplier();

		// Se acumula el tiempo transcurrido para determinar cuántos
		// desplazamientos puede realizar el jugador.
		accumulator += elapsed_seconds;

		// Se procesan los desplazamientos pendientes mientras el
		// tiempo acumulado sea suficiente.
		while (accumulator >= seconds_per_tile) {
			const auto offset =
				direction_offset(movement.direction);
			auto next_position = current_player->get_position();
			next_position.coordinate.x += offset.x;
			next_position.coordinate.y += offset.y;

			if (!is_walkable(next_position)) {
				current_player->set_moving(false);
				accumulator = 0.0;
				break;
			}

			current_player->set_position(next_position);

			// Se descuenta el tiempo utilizado para el desplazamiento,
			// conservando el excedente para futuras actualizaciones.
			accumulator -= seconds_per_tile;
		}
	}
}

std::optional<MapPosition> World::find_spawn_for(const core::PlayerId id) const
{
	for (const auto &[map_id, map] : maps_) {
		if (const auto coordinate = map->get_spawn_position(id)) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}
	for (const auto &[map_id, map] : maps_) {
		if (const auto coordinate = map->find_default_spawn()) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}
	return std::nullopt;
}

math::Coordinate
World::direction_offset(const core::Direction direction) noexcept
{
	switch (direction) {
	case core::Direction::North:
		return math::Coordinate{ 0, -1 };
	case core::Direction::South:
		return math::Coordinate{ 0, 1 };
	case core::Direction::East:
		return math::Coordinate{ 1, 0 };
	case core::Direction::West:
		return math::Coordinate{ -1, 0 };
	}
	return math::Coordinate{};
}
} // namespace domain::world
