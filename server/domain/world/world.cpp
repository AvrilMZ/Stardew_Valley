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
	const core::MapId id = map->get_id();
	maps_[id] = std::move(map);
}

const Map* World::find_map(const core::MapId id) const noexcept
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

Map* World::find_map(const core::MapId id) noexcept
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

bool World::is_walkable(const MapPosition& position) const noexcept
{
	const Map *map = find_map(position.map_id);
	if (!map) {
		return false;
	}
	const Tile *tile = map->tile_at(position.coordinate);
	return tile != nullptr && tile->properties.walkable;
}

player::Player* World::add_player(const core::PlayerId id,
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

player::Player* World::find_player(const core::PlayerId id) noexcept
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

const player::Player*
World::find_player(const core::PlayerId id) const noexcept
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

std::vector<player::Player*> World::all_players()
{
	std::vector<player::Player*> result;
	result.reserve(players_.size());
	for (const std::unordered_map<
		     core::PlayerId,
		     std::unique_ptr<player::Player>>::value_type &entry :
	     players_) {
		result.push_back(entry.second.get());
	}
	return result;
}

void World::update(const std::chrono::duration<double> dt)
{
	const double elapsed_seconds = dt.count();
	if (elapsed_seconds <= 0.0) {
		return;
	}

	for (std::unordered_map<core::PlayerId,
				std::unique_ptr<player::Player>>::value_type &entry :
	     players_) {
		const core::PlayerId &id = entry.first;
		std::unique_ptr<player::Player> &player_ptr = entry.second;
		player::Player *current_player = player_ptr.get();
		double &accumulator = move_accumulators_[id];
		const player::MovementState &movement =
			current_player->get_movement();

		if (!movement.is_moving) {
			accumulator = 0.0;
			continue;
		}

		accumulator += elapsed_seconds;
		while (accumulator >= seconds_per_tile_) {
			const math::Coordinate offset =
				direction_offset(movement.direction);
			MapPosition next_position =
				current_player->get_position();
			next_position.coordinate.x += offset.x;
			next_position.coordinate.y += offset.y;

			if (!is_walkable(next_position)) {
				current_player->set_moving(false);
				accumulator = 0.0;
				break;
			}

			current_player->set_position(next_position);
			accumulator -= seconds_per_tile_;
		}
	}
}

std::optional<MapPosition>
World::find_spawn_for(const core::PlayerId id) const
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

math::Coordinate World::direction_offset(const core::Direction direction) noexcept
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
