//
// Created by avril on 13/10/26.
//
#include "world.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "common/config.h"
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
	const core::MapId id = map->get_id();
	maps_[id] = std::move(map);
}

const Map *World::find_map(const core::MapId id) const noexcept
{
	if (const std::unordered_map<
		    core::MapId,
		    std::unique_ptr<Map>>::const_iterator it =
		    maps_.find(id);
	    it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

Map *World::find_map(const core::MapId id) noexcept
{
	if (const std::unordered_map<
		    core::MapId,
		    std::unique_ptr<Map>>::iterator it = maps_.find(id);
	    it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::size_t World::map_count() const noexcept
{
	return maps_.size();
}

std::vector<Map*> World::all_maps()
{
	std::vector<Map*> result;
	result.reserve(maps_.size());
	for (std::unordered_map<core::MapId,
				std::unique_ptr<Map>>::value_type &entry : maps_) {
		result.push_back(entry.second.get());
	}
	return result;
}

std::vector<const Map*> World::all_maps() const
{
	std::vector<const Map*> result;
	result.reserve(maps_.size());
	for (const std::unordered_map<
		     core::MapId, std::unique_ptr<Map>>::value_type &entry :
	     maps_) {
		result.push_back(entry.second.get());
	}
	return result;
}

bool World::is_walkable(const MapPosition& position) const noexcept
{
	const Map *map = find_map(position.map_id);
	if (!map) {
		return false;
	}
	const Tile *tile = map->tile_at(position.coordinate);
	return tile != nullptr && tile->properties.walkable;
}

bool World::is_area_walkable(const core::MapId map_id,
			     const math::Coordinate &units) const noexcept
{
	if (units.x < 0 || units.y < 0) {
		return false;
	}

	const int first_x = units.x / UNITS_PER_TILE;
	const int first_y = units.y / UNITS_PER_TILE;
	const int last_x = (units.x + UNITS_PER_TILE - 1) / UNITS_PER_TILE;
	const int last_y = (units.y + UNITS_PER_TILE - 1) / UNITS_PER_TILE;

	for (int y = first_y; y <= last_y; ++y) {
		for (int x = first_x; x <= last_x; ++x) {
			if (!is_walkable(MapPosition{
				    map_id, math::Coordinate{ x, y } })) {
				return false;
			}
		}
	}
	return true;
}

player::Player *World::add_player(const core::PlayerId id,
				  const std::string_view name)
{
	if (player::Player *existing = find_player(id)) {
		return existing;
	}

	const std::optional<MapPosition> spawn = find_spawn_for(id);
	if (!spawn) {
		return nullptr;
	}

	std::unique_ptr<player::Player> new_player =
		std::make_unique<player::Player>(id, name, *spawn);
	player::Player *raw = new_player.get();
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
	if (const std::unordered_map<
		    core::PlayerId,
		    std::unique_ptr<player::Player>>::iterator it =
		    players_.find(id);
	    it != players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

const player::Player *World::find_player(const core::PlayerId id) const noexcept
{
	if (const std::unordered_map<
		    core::PlayerId,
		    std::unique_ptr<player::Player>>::const_iterator it =
		    players_.find(id);
	    it != players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::vector<player::Player *> World::all_players()
{
	std::vector<player::Player *> result;
	result.reserve(players_.size());
	for (const std::unordered_map<
		     core::PlayerId,
		     std::unique_ptr<player::Player>>::value_type &entry :
	     players_) {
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

		if (!current_player->can_act() || !movement.is_moving) {
			current_player->set_moving(false);
			accumulator = 0.0;
			continue;
		}

		// A baja energía el jugador camina a la mitad de velocidad.
		const double units_per_second =
			UNITS_PER_TILE / seconds_per_tile_ *
			current_player->get_speed_multiplier();

		accumulator += elapsed_seconds * units_per_second;

		const auto offset =
			core::DirectionUtils::offset(movement.direction);
		const auto map_id = current_player->get_position().map_id;
		while (accumulator >= 1.0) {
			auto next = current_player->get_units();
			next.x += offset.x;
			next.y += offset.y;

			// Contra una pared se frena justo en el borde.
			if (!is_area_walkable(map_id, next)) {
				current_player->set_moving(false);
				accumulator = 0.0;
				break;
			}

			current_player->set_units(next);
			accumulator -= 1.0;
		}
	}
}

std::optional<MapPosition> World::find_spawn_for(const core::PlayerId id) const
{
	for (const std::unordered_map<
		     core::MapId,
		     std::unique_ptr<Map>>::value_type &entry :
	     maps_) {
		const core::MapId &map_id = entry.first;
		const std::unique_ptr<Map> &map = entry.second;
		if (const std::optional<math::Coordinate> coordinate =
			    map->get_spawn_position(id)) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}
	for (const std::unordered_map<
		     core::MapId,
		     std::unique_ptr<Map>>::value_type &entry :
	     maps_) {
		const core::MapId &map_id = entry.first;
		const std::unique_ptr<Map> &map = entry.second;
		if (const std::optional<math::Coordinate> coordinate =
			    map->find_default_spawn()) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}
	return std::nullopt;
}
} // namespace domain::world
