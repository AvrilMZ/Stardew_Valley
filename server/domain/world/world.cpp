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
	// Elimino las asignaciones de cabañas del mapa que se está reemplazando
	const core::MapId id = map->get_id();
	for (auto assignment = cabin_by_player_.begin();
	     assignment != cabin_by_player_.end();) {
		if (assignment->second.map_id == id) {
			assignment = cabin_by_player_.erase(assignment);
		} else {
			++assignment;
		}
	}

	std::erase(map_order_, id);
	map_order_.push_back(id);

	std::erase(home_map_ids_, id);
	if (map->get_type() == MapType::HomeInterior) {
		home_map_ids_.push_back(id);
	}

	// Sincronizo los IDs de placeables sincronizado con los objetos ya cargados.
	for (const decoration::Placeable *placeable :
	     map->get_all_placeables()) {
		const std::uint32_t value = placeable->get_id().value();
		if (value >= next_placeable_id_.value()) {
			next_placeable_id_ = core::PlaceableId{ value + 1 };
		}
	}

	maps_[id] = std::move(map);

	// Actualizo la asignacion de cabañas
	refresh_cabins();
}

void World::clear_maps() noexcept
{
	maps_.clear();
	map_order_.clear();
	home_map_ids_.clear();
	cabins_.clear();
	cabin_by_player_.clear();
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
	for (const core::MapId id : map_order_) {
		const std::unordered_map<
			core::MapId, std::unique_ptr<Map> >::const_iterator it =
			maps_.find(id);
		if (it != maps_.end() &&
		    it->second->get_type() == MapType::Farm) {
			return it->second->get_cabin_count();
		}
	}
	return 0;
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
				  const Customization::Character &character)
{
	if (player::Player *existing = find_player(id)) {
		return existing;
	}

	if (player::Player *existing = find_disconnected_player(id)) {
		auto it = disconnected_players_.find(id);
		connected_players_.emplace(id, std::move(it->second));
		disconnected_players_.erase(id);
		move_accumulators_[id] = 0.0;
		return existing;
	}

	assign_available_cabin(id);
	assign_available_bed(id);

	const std::optional<MapPosition> spawn = find_spawn_for(id);
	if (!spawn) {
		return nullptr;
	}

	std::unique_ptr<player::Player> new_player =
		std::make_unique<player::Player>(id, character, *spawn);
	player::Player *raw = new_player.get();
	connected_players_[id] = std::move(new_player);
	move_accumulators_[id] = 0.0;
	return raw;
}

void World::remove_player(const core::PlayerId id)
{
	if (player::Player *existing = find_player(id)) {
		auto it = connected_players_.find(id);
		disconnected_players_.emplace(id, std::move(it->second));
		connected_players_.erase(id);
		existing->set_moving(false);
		move_accumulators_.erase(id);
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
	for (auto &map : maps_) {
		if (auto *bed = map.second->find_bed(id)) {
			return bed;
		}
	}
	return nullptr;
}

const decoration::Bed *World::find_bed(const core::PlayerId id) const noexcept
{
	for (auto &entry : maps_) {
		if (auto *bed = entry.second->find_bed(id)) {
			return bed;
		}
	}
	return nullptr;
}

std::optional<MapPosition>
World::get_respawn_position(const core::PlayerId id) const noexcept
{
	return find_spawn_for(id);
}

void World::assign_available_bed(const core::PlayerId id) noexcept
{
	if (find_bed(id) != nullptr) {
		return;
	}

	const auto cabin_assignment = cabin_by_player_.find(id);
	if (cabin_assignment != cabin_by_player_.end()) {
		// Busco la cabaña previamente asignada al jugador.
		const auto cabin = std::ranges::find_if(
			cabins_, [&cabin_assignment](const Cabin &candidate) {
				return candidate.id == cabin_assignment->second;
			});
		if (cabin != cabins_.end() &&
		    cabin->interior_map_id.has_value()) {
			if (Map *interior = find_map(*cabin->interior_map_id)) {
				// Ocupo la cama
				(void)interior->assign_available_bed(id);
			}
		}
		return;
	}

	// Le asigno una cualquiera
	for (const core::MapId map_id : map_order_) {
		const std::unordered_map<core::MapId,
					 std::unique_ptr<Map> >::iterator it =
			maps_.find(map_id);
		if (it != maps_.end() && it->second->assign_available_bed(id)) {
			return;
		}
	}
}

void World::assign_available_cabin(const core::PlayerId id) noexcept
{
	const auto current = cabin_by_player_.find(id);
	if (current != cabin_by_player_.end()) {
		return;
	}

	for (const Cabin &cabin : cabins_) {
		const bool assigned = std::ranges::any_of(
			cabin_by_player_, [&cabin](const auto &entry) {
				return entry.second == cabin.id;
			});
		if (!assigned) {
			cabin_by_player_.emplace(id, cabin.id);
			return;
		}
	}
}

void World::refresh_cabins()
{
	std::vector<Cabin> refreshed;
	for (const core::MapId map_id : map_order_) {
		const auto map_it = maps_.find(map_id);
		if (map_it == maps_.end()) {
			continue;
		}

		// El ordinal identifica la cabaña dentro de su mapa.
		std::size_t ordinal = 0;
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
					MapPosition{ .map_id = map_id,
						     .coordinate =
							     element.position },
				.interior_map_id = std::nullopt,
			});
		}
	}

	// Realizo la asignacion por indice, manteniendo el orden
	// en que se registraron las cabañas y sus mapas interiores.
	for (std::size_t index = 0;
	     index < refreshed.size() && index < home_map_ids_.size();
	     ++index) {
		refreshed[index].interior_map_id = home_map_ids_[index];
	}

	cabins_ = std::move(refreshed);
	for (auto assignment = cabin_by_player_.begin();
	     assignment != cabin_by_player_.end();) {
		const bool cabin_exists = std::ranges::any_of(
			cabins_, [&assignment](const Cabin &cabin) {
				return cabin.id == assignment->second;
			});
		if (cabin_exists) {
			++assignment;
		} else {
			// Descarto asignaciones obsoletas
			assignment = cabin_by_player_.erase(assignment);
		}
	}
}

void World::update(const std::chrono::duration<double> dt)
{
	const double elapsed_seconds = dt.count();
	if (elapsed_seconds <= 0.0) {
		return;
	}

	// cppcheck-suppress unassignedVariable
	for (auto &[id, player_ptr] : connected_players_) {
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

			const math::Coordinate previous_tile =
				current_player->get_position().coordinate;
			current_player->set_units(next);
			accumulator -= 1.0;

			// El tile cambia al pasar la mitad del siguiente. Sólo en ese
			// momento se comprueba si el jugador entró a un portal.
			const MapPosition position =
				current_player->get_position();
			if (position.coordinate == previous_tile) {
				continue;
			}

			const Map *map = find_map(position.map_id);
			if (map == nullptr) {
				continue;
			}

			const std::optional<MapPosition> target =
				map->portal_at(position.coordinate);
			if (!target.has_value() ||
			    find_map(target->map_id) == nullptr) {
				continue;
			}

			current_player->set_position(*target);
			current_player->set_moving(false);
			accumulator = 0.0;
			break;
		}
	}
}

std::optional<MapPosition>
World::find_spawn_for(const core::PlayerId id) const noexcept
{
	// Posición de aparición asignada al jugador en alguno de los mapas.
	for (const core::MapId map_id : map_order_) {
		const auto it = maps_.find(map_id);
		if (it == maps_.end()) {
			continue;
		}
		if (const std::optional<math::Coordinate> coordinate =
			    it->second->get_spawn_position(id)) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}

	// Posición predeterminada del interior asociado a la cabaña del jugador.
	// (Caso de no tener cama)
	const auto assignment = cabin_by_player_.find(id);
	if (assignment != cabin_by_player_.end()) {
		const auto cabin = std::ranges::find_if(
			cabins_, [&assignment](const Cabin &candidate) {
				return candidate.id == assignment->second;
			});
		if (cabin != cabins_.end() &&
		    cabin->interior_map_id.has_value()) {
			const core::MapId home_id = *cabin->interior_map_id;
			const auto home = maps_.find(home_id);
			if (home != maps_.end()) {
				if (const std::optional<math::Coordinate> coordinate =
					    home->second->find_default_spawn()) {
					return MapPosition{
						.map_id = home_id,
						.coordinate = *coordinate
					};
				}
			}
		}
	}

	// Posición predeterminada en cualquier cabaña disponible.
	// (Caso de no tener cabaña)
	for (const core::MapId home_id : home_map_ids_) {
		const auto home = maps_.find(home_id);
		if (home != maps_.end()) {
			if (const std::optional<math::Coordinate> coordinate =
				    home->second->find_default_spawn()) {
				return MapPosition{ .map_id = home_id,
						    .coordinate = *coordinate };
			}
		}
	}

	// Posición predeterminada de cualquier mapa disponible.
	// (Caso que no haya cabañas)
	for (const core::MapId map_id : map_order_) {
		const auto it = maps_.find(map_id);
		if (it == maps_.end()) {
			continue;
		}
		if (const std::optional<math::Coordinate> coordinate =
			    it->second->find_default_spawn()) {
			return MapPosition{ .map_id = map_id,
					    .coordinate = *coordinate };
		}
	}
	return std::nullopt;
}
} // namespace domain::world
