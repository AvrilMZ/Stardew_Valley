//
// Created by avril on 13/10/26.
//
#include "world.h"

namespace domain::world
{
void World::add_map(std::unique_ptr<Map> map) {
	const auto id = map->get_id();
	maps_[id] = std::move(map);
}

const Map* World::find_map(const core::MapId id) const noexcept {
	if (const auto it = maps_.find(id); it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

Map* World::find_map(const core::MapId id) noexcept {
	if (const auto it = maps_.find(id); it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::size_t World::map_count() const noexcept {
	return maps_.size();
}

bool World::is_walkable(const MapPosition& position) const noexcept {
	const auto* map = find_map(position.map_id);
	if (!map) {
		return false;
	}
	const auto* tile = map->tile_at(position.coordinate);
	return tile != nullptr && tile->properties.walkable;
}

std::optional<MapPosition> World::find_spawn_for(const core::PlayerId id) const
{
	// Busco si tiene cama
	for (const auto& [map_id, map] : maps_) {
		if (const auto coord = map->get_spawn_position(id)) {
			return MapPosition{ .map_id = map_id, .coordinate = *coord };
		}
	}
	return std::nullopt;
}

void World::add_player(const core::PlayerId id, std::string_view name)
{
	const auto spawn = find_spawn_for(id);
	if (!spawn) {
		return;
	}
	auto player = std::make_unique<player::Player>(id, name, *spawn);
	players_[id] = std::move(player);
}
} // namespace domain::world