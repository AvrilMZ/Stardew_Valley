#include "world_spawn_service.h"

#include <algorithm>
#include <optional>

#include "server/domain/world/map/tile_units.h"
#include "map/position_search.h"

namespace domain::world
{
WorldSpawnService::WorldSpawnService(
	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps,
	const std::vector<core::MapId> &map_order)
	: maps_(maps)
	, map_order_(map_order)
{
}

void WorldSpawnService::map_added(const Map &map)
{
	const core::MapId id = map.get_id();
	std::erase(home_map_ids_, id);
	if (map.get_type() == MapType::HomeInterior) {
		home_map_ids_.push_back(id);
	}
	refresh_cabins();
}

void WorldSpawnService::map_removed(const core::MapId map_id)
{
	std::erase(home_map_ids_, map_id);
	for (auto assignment = cabin_by_player_.begin();
	     assignment != cabin_by_player_.end();) {
		if (assignment->second.map_id == map_id) {
			assignment = cabin_by_player_.erase(assignment);
		} else {
			++assignment;
		}
	}
}

void WorldSpawnService::clear()
{
	home_map_ids_.clear();
	cabins_.clear();
	cabin_by_player_.clear();
}

void WorldSpawnService::assign_available_cabin(const core::PlayerId player_id)
{
	if (cabin_by_player_.contains(player_id)) {
		return;
	}

	// Asigno la primer cabaña libre que encuentro
	for (const Cabin &cabin : cabins_) {
		bool assigned = false;
		// cppcheck-suppress useStlAlgorithm
		for (const auto &assignment : cabin_by_player_) {
			if (assignment.second == cabin.id) {
				assigned = true;
				break;
			}
		}
		if (!assigned) {
			cabin_by_player_.emplace(player_id, cabin.id);
			return;
		}
	}
}

void WorldSpawnService::assign_available_bed(const core::PlayerId player_id)
{
	// Si ya tiene una cama en algun mapa lo salteo.
	for (const auto &[map_id, map] : maps_) {
		(void)map_id;
		if (map->find_bed(player_id) != nullptr) {
			return;
		}
	}

	// Si el jugador tiene cabaña asignada la cama debe ser de ese interior.
	if (cabin_by_player_.contains(player_id)) {
		if (const Cabin *cabin = find_assigned_cabin(player_id)) {
			if (cabin->interior_map_id.has_value()) {
				const auto interior =
					maps_.find(*cabin->interior_map_id);
				if (interior != maps_.end()) {
					(void)interior->second
						->assign_available_bed(
							player_id);
				}
			}
		}
		return;
	}

	// Si no tiene cabaña uso el primer mapa de `map_order_` con cama disponible.
	for (const core::MapId map_id : map_order_) {
		const auto map = maps_.find(map_id);
		if (map != maps_.end() &&
		    map->second->assign_available_bed(player_id)) {
			return;
		}
	}
}

decoration::Bed *
WorldSpawnService::find_bed(const core::PlayerId player_id) noexcept
{
	for (const auto &[map_id, map] : maps_) {
		(void)map_id;
		if (decoration::Bed *bed = map->find_bed(player_id)) {
			return bed;
		}
	}
	return nullptr;
}

std::vector<WorldSpawnService::Cabin> WorldSpawnService::build_cabins() const
{
	std::vector<Cabin> cabins;
	for (const core::MapId map_id : map_order_) {
		const auto map_it = maps_.find(map_id);
		if (map_it == maps_.end()) {
			continue;
		}

		std::size_t ordinal = 0; // Por mapa
		for (const MapElement &element :
		     map_it->second->get_elements()) {
			if (element.type != MapElementType::Cabin) {
				continue;
			}
			const CabinId cabin_id{ .map_id = map_id,
						.ordinal = ordinal++ };
			cabins.push_back(Cabin{
				.id = cabin_id,
				.interior_map_id = std::nullopt,
			});
		}
	}
	return cabins;
}

void WorldSpawnService::remove_missing_assignments() noexcept
{
	for (auto assignment = cabin_by_player_.begin();
	     assignment != cabin_by_player_.end();) {
		bool exists = false;
		// cppcheck-suppress useStlAlgorithm
		for (const Cabin &cabin : cabins_) {
			if (cabin.id == assignment->second) {
				exists = true;
				break;
			}
		}
		if (exists) {
			++assignment;
		} else {
			assignment = cabin_by_player_.erase(assignment);
		}
	}
}

void WorldSpawnService::refresh_cabins()
{
	std::vector<Cabin> refreshed = build_cabins();

	// Emparejamiento posicional de interiores (si hay extra se ignoran)
	for (std::size_t index = 0;
	     index < refreshed.size() && index < home_map_ids_.size();
	     ++index) {
		refreshed[index].interior_map_id = home_map_ids_[index];
	}
	cabins_ = std::move(refreshed);

	remove_missing_assignments();
}

std::optional<MapPosition>
WorldSpawnService::find_spawn(const core::PlayerId player_id) const noexcept
{
	return find_spawn_for(player_id);
}

std::optional<MapPosition>
WorldSpawnService::find_spawn_for(const core::PlayerId player_id) const noexcept
{
	if (const auto spawn = find_bed_spawn(player_id)) {
		return spawn;
	}
	if (const auto spawn = find_cabin_spawn(player_id)) {
		return spawn;
	}
	if (const auto spawn = first_default_spawn(home_map_ids_)) {
		return spawn;
	}
	return first_default_spawn(map_order_);
}

const WorldSpawnService::Cabin *WorldSpawnService::find_assigned_cabin(
	const core::PlayerId player_id) const noexcept
{
	const auto assignment = cabin_by_player_.find(player_id);
	if (assignment == cabin_by_player_.end()) {
		return nullptr;
	}
	// cppcheck-suppress useStlAlgorithm
	for (const Cabin &cabin : cabins_) {
		if (cabin.id == assignment->second) {
			return &cabin;
		}
	}
	return nullptr;
}

std::optional<MapPosition>
WorldSpawnService::find_bed_spawn(const core::PlayerId player_id) const noexcept
{
	for (const core::MapId map_id : map_order_) {
		const auto it = maps_.find(map_id);
		if (it == maps_.end()) {
			continue;
		}
		const std::optional<math::Coordinate> coordinate =
			it->second->get_spawn_position(player_id);
		if (!coordinate.has_value()) {
			continue;
		}
		// La cama puede tener al lado un mueble que bloquee su tile
		// entonces busca otra posicion libre cerca de la cama.
		if (it->second->is_area_walkable(
			    TileUnits::origin(*coordinate))) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
		if (const std::optional<math::Coordinate> nearby =
			    PositionSearch::find_free_near(*it->second,
							   *coordinate)) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *nearby };
		}
	}
	return std::nullopt;
}

std::optional<MapPosition> WorldSpawnService::find_cabin_spawn(
	const core::PlayerId player_id) const noexcept
{
	const Cabin *cabin = find_assigned_cabin(player_id);
	if (cabin == nullptr || !cabin->interior_map_id.has_value()) {
		return std::nullopt;
	}
	return default_spawn(*cabin->interior_map_id);
}

std::optional<MapPosition>
WorldSpawnService::default_spawn(const core::MapId map_id) const noexcept
{
	const auto it = maps_.find(map_id);
	if (it == maps_.end()) {
		return std::nullopt;
	}
	const std::optional<math::Coordinate> coordinate =
		PositionSearch::find_default(*it->second);
	if (!coordinate.has_value()) {
		return std::nullopt;
	}
	return MapPosition{ .map_id = map_id, .coordinate = *coordinate };
}

std::optional<MapPosition> WorldSpawnService::first_default_spawn(
	const std::vector<core::MapId> &map_ids) const noexcept
{
	for (const core::MapId map_id : map_ids) {
		if (const auto spawn = default_spawn(map_id)) {
			return spawn;
		}
	}
	return std::nullopt;
}
} // namespace domain::world
