#include "world_spawn_service.h"

#include <algorithm>
#include <optional>
#include <ranges>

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
	refresh_cabins();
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
		const bool assigned = std::ranges::any_of(
			cabin_by_player_, [&cabin](const auto &entry) {
				return entry.second == cabin.id;
			});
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
	const auto cabin_assignment = cabin_by_player_.find(player_id);
	if (cabin_assignment != cabin_by_player_.end()) {
		const auto cabin = std::ranges::find_if(
			cabins_, [&cabin_assignment](const Cabin &candidate) {
				return candidate.id == cabin_assignment->second;
			});
		if (cabin != cabins_.end() &&
		    cabin->interior_map_id.has_value()) {
			const auto interior =
				maps_.find(*cabin->interior_map_id);
			if (interior != maps_.end()) {
				(void)interior->second->assign_available_bed(
					player_id);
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

const decoration::Bed *
WorldSpawnService::find_bed(const core::PlayerId player_id) const noexcept
{
	for (const auto &[map_id, map] : maps_) {
		(void)map_id;
		if (const decoration::Bed *bed = map->find_bed(player_id)) {
			return bed;
		}
	}
	return nullptr;
}

void WorldSpawnService::refresh_cabins()
{
	// Reconstruye cabins_ desde cero.
	std::vector<Cabin> refreshed;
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
			refreshed.push_back(Cabin{
				.id = cabin_id,
				.location =
					MapPosition{
						.map_id = map_id,
						.coordinate = element.position,
					},
				.interior_map_id = std::nullopt,
			});
		}
	}

	// Emparejamiento posicional de interiores (si hay extra se ignoran)
	for (std::size_t index = 0;
	     index < refreshed.size() && index < home_map_ids_.size();
	     ++index) {
		refreshed[index].interior_map_id = home_map_ids_[index];
	}
	cabins_ = std::move(refreshed);

	// Elimina asignaciones jugador cabaña cuyo id ya no existe tras el refresh.
	for (auto assignment = cabin_by_player_.begin();
	     assignment != cabin_by_player_.end();) {
		const bool exists = std::ranges::any_of(
			cabins_, [&assignment](const Cabin &cabin) {
				return cabin.id == assignment->second;
			});
		if (exists) {
			++assignment;
		} else {
			assignment = cabin_by_player_.erase(assignment);
		}
	}
}

int WorldSpawnService::max_players() const noexcept
{
	for (const core::MapId id : map_order_) {
		const auto it = maps_.find(id);
		if (it != maps_.end() &&
		    it->second->get_type() == MapType::Farm) {
			return it->second->get_cabin_count();
		}
	}
	return 0;
}

std::optional<MapPosition>
WorldSpawnService::find_spawn(const core::PlayerId player_id) const noexcept
{
	return find_spawn_for(player_id);
}

std::optional<MapPosition>
WorldSpawnService::find_spawn_for(const core::PlayerId player_id) const noexcept
{
	// Busco su cama
	for (const core::MapId map_id : map_order_) {
		const auto it = maps_.find(map_id);
		if (it == maps_.end()) {
			continue;
		}
		if (const std::optional<math::Coordinate> coordinate =
			    it->second->get_spawn_position(player_id)) {
			// La cama puede tener al lado un mueble que bloquee su tile
			// entonces busca otra posicion libre cerca de la cama.
			if (it->second->is_area_walkable(
				    TileUnits::origin(*coordinate))) {
				return MapPosition{
					.map_id = map_id,
					.coordinate = *coordinate,
				};
			}
			if (const std::optional<math::Coordinate> nearby =
				    PositionSearch::find_free_near(
					    *it->second, *coordinate)) {
				return MapPosition{ .map_id = map_id,
						    .coordinate = *nearby };
			}
		}
	}

	// No tiene cama => Lugar libre en su cabaña
	const auto assignment = cabin_by_player_.find(player_id);
	if (assignment != cabin_by_player_.end()) {
		const auto cabin = std::ranges::find_if(
			cabins_, [&assignment](const Cabin &candidate) {
				return candidate.id == assignment->second;
			});
		if (cabin != cabins_.end() &&
		    cabin->interior_map_id.has_value()) {
			const auto home = maps_.find(*cabin->interior_map_id);
			if (home != maps_.end()) {
				if (const std::optional<math::Coordinate> coordinate =
					    PositionSearch::find_default(*home->second)) {
					return MapPosition{
						.map_id =
							*cabin->interior_map_id,
						.coordinate = *coordinate,
					};
				}
			}
		}
	}

	// No tiene cabaña => Lugar libre en alguna cabaña
	for (const core::MapId home_id : home_map_ids_) {
		const auto home = maps_.find(home_id);
		if (home != maps_.end()) {
			if (const std::optional<math::Coordinate> coordinate =
				    PositionSearch::find_default(*home->second)) {
				return MapPosition{
					.map_id = home_id,
					.coordinate = *coordinate,
				};
			}
		}
	}

	// No hay cabañas => Primer lugar libre en cualquier mapa
	for (const core::MapId map_id : map_order_) {
		const auto it = maps_.find(map_id);
		if (it == maps_.end()) {
			continue;
		}
		if (const std::optional<math::Coordinate> coordinate =
			    PositionSearch::find_default(*it->second)) {
			return MapPosition{
				.map_id = map_id,
				.coordinate = *coordinate,
			};
		}
	}
	return std::nullopt;
}
} // namespace domain::world
