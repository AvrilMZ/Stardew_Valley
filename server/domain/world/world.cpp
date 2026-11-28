//
// Created by avril on 13/10/26.
//
#include "world.h"

#include <algorithm>
#include <iterator>

#include "common/config.h"
#include "map/tile_units.h"
#include <utility>

namespace domain::world
{
World::World(const double move_speed_tiles_per_second)
	: spawn_service_(maps_, map_order_)
	, movement_service_(move_speed_tiles_per_second, *this)
{
}

void World::add_map(std::unique_ptr<Map> map)
{
	// Elimino las asignaciones de cabañas del mapa que se está reemplazando
	const core::MapId id = map->get_id();
	spawn_service_.map_removed(id);

	std::erase(map_order_, id);
	map_order_.push_back(id);

	// Sincronizo los IDs de placeables sincronizado con los objetos ya cargados.
	for (const decoration::Placeable *placeable :
	     map->get_all_placeables()) {
		const std::uint32_t value = placeable->get_id().value();
		if (value >= next_placeable_id_.value()) {
			next_placeable_id_ = core::PlaceableId{ value + 1 };
		}
	}

	maps_[id] = std::move(map);
	spawn_service_.map_added(*maps_[id]);
}

void World::clear_maps() noexcept
{
	maps_.clear();
	map_order_.clear();
	spawn_service_.clear();
	next_placeable_id_ = core::PlaceableId{ 1 };
}

const Map *World::find_map(const core::MapId id) const noexcept
{
	if (const std::unordered_map<core::MapId,
				     std::unique_ptr<Map> >::const_iterator it =
		    maps_.find(id);
	    it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

Map *World::find_map(const core::MapId id) noexcept
{
	if (const std::unordered_map<core::MapId,
				     std::unique_ptr<Map> >::iterator it =
		    maps_.find(id);
	    it != maps_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::size_t World::map_count() const noexcept
{
	return maps_.size();
}

int World::max_players() const noexcept
{
	return spawn_service_.max_players();
}

core::PlaceableId World::next_placeable_id() noexcept
{
	const core::PlaceableId current = next_placeable_id_;
	++next_placeable_id_;
	return current;
}

std::vector<Map *> World::all_maps()
{
	std::vector<Map *> result;
	result.reserve(map_order_.size());
	for (const core::MapId id : map_order_) {
		const std::unordered_map<core::MapId,
					 std::unique_ptr<Map> >::iterator it =
			maps_.find(id);
		if (it != maps_.end()) {
			result.push_back(it->second.get());
		}
	}
	return result;
}

std::vector<const Map *> World::all_maps() const
{
	std::vector<const Map *> result;
	result.reserve(map_order_.size());
	for (const core::MapId id : map_order_) {
		const std::unordered_map<
			core::MapId, std::unique_ptr<Map> >::const_iterator it =
			maps_.find(id);
		if (it != maps_.end()) {
			result.push_back(it->second.get());
		}
	}
	return result;
}

bool World::is_walkable(const MapPosition &position) const noexcept
{
	const Map *map = find_map(position.map_id);
	if (!map) {
		return false;
	}
	return map->is_walkable(position.coordinate);
}

player::Player *World::add_player(const core::PlayerId id,
				  const Customization::Character &character)
{
	if (player::Player *existing = find_player(id)) {
		return existing;
	}

	if (player::Player *existing = find_disconnected_player(id)) {
		auto it = disconnected_players_.find(id);
		connected_players_.emplace(id, std::move(it->second));
		disconnected_players_.erase(id);
		movement_service_.reset(id);
		return existing;
	}

	spawn_service_.assign_available_cabin(id);
	spawn_service_.assign_available_bed(id);

	const std::optional<MapPosition> spawn = spawn_service_.find_spawn(id);
	if (!spawn) {
		return nullptr;
	}

	std::unique_ptr<player::Player> new_player =
		std::make_unique<player::Player>(id, character, *spawn);
	player::Player *raw = new_player.get();
	connected_players_[id] = std::move(new_player);
	movement_service_.reset(id);
	return raw;
}

void World::remove_player(const core::PlayerId id)
{
	if (player::Player *existing = find_player(id)) {
		auto it = connected_players_.find(id);
		disconnected_players_.emplace(id, std::move(it->second));
		connected_players_.erase(id);
		existing->set_moving(false);
		movement_service_.remove(id);
	}
}

player::Player *World::find_player(const core::PlayerId id) noexcept
{
	if (const std::unordered_map<core::PlayerId,
				     std::unique_ptr<player::Player> >::iterator
		    it = connected_players_.find(id);
	    it != connected_players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

player::Player *World::find_disconnected_player(core::PlayerId id) noexcept
{
	if (const std::unordered_map<
		    core::PlayerId,
		    std::unique_ptr<player::Player> >::const_iterator it =
		    disconnected_players_.find(id);
	    it != disconnected_players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::vector<player::Player *> World::all_connected_players()
{
	std::vector<player::Player *> result;
	result.reserve(connected_players_.size());
	for (const std::unordered_map<
		     core::PlayerId,
		     std::unique_ptr<player::Player> >::value_type &entry :
	     connected_players_) {
		// cppcheck-suppress useStlAlgorithm
		result.push_back(entry.second.get());
	}
	return result;
}

decoration::Bed *World::find_bed(const core::PlayerId id) noexcept
{
	return spawn_service_.find_bed(id);
}

const decoration::Bed *World::find_bed(const core::PlayerId id) const noexcept
{
	return spawn_service_.find_bed(id);
}

std::optional<MapPosition>
World::get_respawn_position(const core::PlayerId id) const noexcept
{
	return spawn_service_.find_spawn(id);
}

void World::set_collision_entities(
	std::vector<const MovableEntity *> entities) noexcept
{
	collisions_.set_entities(std::move(entities));
}

bool World::is_occupied(const MovableEntity &entity,
			const math::Coordinate &units) const noexcept
{
	const core::MapId map_id = entity.get_position().map_id;
	const Map *map = find_map(map_id);
	if (map != nullptr) {
		// En un portal no se aplica la colisión entre entidades dinamicas.
		// Se mira el área que ocupa la entidad para poder entrar al portal.
		const math::Coordinate first = TileUnits::first(units);
		const math::Coordinate last = TileUnits::last(units);
		for (int y = first.y; y <= last.y; ++y) {
			for (int x = first.x; x <= last.x; ++x) {
				if (map->portal_at({ x, y }).has_value()) {
					return false;
				}
			}
		}
	}
	return collisions_.is_occupied(entity, map_id, units);
}

bool World::can_occupy(const MovableEntity &entity,
		       const math::Coordinate &units) const noexcept
{
	const Map *map = find_map(entity.get_position().map_id);
	return map != nullptr && map->is_area_walkable(units) &&
	       !is_occupied(entity, units);
}

void World::update(const std::chrono::duration<double> dt)
{
	movement_service_.update(dt, connected_players_, maps_);
}
} // namespace domain::world
