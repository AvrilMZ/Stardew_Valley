#include "server/application/dungeon/trap_service.h"

#include <cmath>
#include <string>

#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"
#include "server/domain/world/map/tile.h"
#include "server/domain/world/map/position_search.h"

namespace application::dungeon
{
using domain::config::GameConfig;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapType;
using domain::world::PositionSearch;
using domain::world::Tile;
using domain::world::World;

const char *TrapService::trap_name(const TrapType type) noexcept
{
	if (type == TrapType::FloorSpikes) {
		return "spikes";
	}
	return "flamethrower";
}

const GameConfig::TrapStats &TrapService::trap_stats(const GameConfig &config,
						     const TrapType type)
{
	return config.traps.at(trap_name(type));
}

bool TrapService::affects_player(const Trap &trap,
				 const math::Coordinate &coordinate) noexcept
{
	const math::Coordinate &trap_coordinate = trap.position.coordinate;
	if (trap.type == TrapType::FloorSpikes) {
		return coordinate == trap_coordinate;
	}

	return std::abs(coordinate.x - trap_coordinate.x) +
		       std::abs(coordinate.y - trap_coordinate.y) ==
	       1;
}

TrapService::TrapService(player::PlayerManager &players, World &world,
			 const GameConfig &config)
	: players_(players)
	, world_(world)
	, config_(config)
	, rng_(std::random_device{}())
{
}

void TrapService::spawn_traps()
{
	traps_.clear();
	next_id_ = core::TrapId{ 1 };

	for (const Map *map : world_.all_maps()) {
		if (map->get_type() == MapType::Cavern) {
			spawn_in_map(*map);
		}
	}
}

void TrapService::spawn_in_map(const Map &map)
{
	const double floor_chance =
		trap_stats(config_, TrapType::FloorSpikes).spawn_chance;
	const double wall_chance =
		trap_stats(config_, TrapType::WallFlamethrower).spawn_chance;

	std::uniform_real_distribution probability(0.0, 1.0);

	for (const math::Coordinate &coordinate :
	     PositionSearch::find_free_tiles(map)) {
		const Tile *tile = map.tile_at(coordinate);
		if (tile == nullptr || !tile->properties.spawn_zone) {
			continue;
		}
		if (floor_chance <= 0.0 || probability(rng_) >= floor_chance) {
			continue;
		}
		add_trap(map, coordinate, TrapType::FloorSpikes);
	}

	for (const MapElement &element : map.get_elements()) {
		if (element.type == MapElementType::Wall &&
		    map.in_bounds(element.position) &&
		    find_at(map.get_id(), element.position) == nullptr) {
			// Una pared que no da a ningún piso no lleva lanzallamas.
			const std::optional<core::Direction> direction =
				flame_direction(map, element.position);
			if (!direction.has_value()) {
				continue;
			}
			if (wall_chance <= 0.0 ||
			    probability(rng_) >= wall_chance) {
				continue;
			}
			add_trap(map, element.position,
				 TrapType::WallFlamethrower, direction.value());
		}
	}
}

std::optional<core::Direction>
TrapService::flame_direction(const Map &map, const math::Coordinate &wall) const
{
	// Primero hacia abajo: es el caso de las paredes de arriba del cuarto.
	constexpr core::Direction directions[] = { core::Direction::South,
						   core::Direction::North,
						   core::Direction::East,
						   core::Direction::West };
	for (const core::Direction direction : directions) {
		const math::Coordinate offset =
			core::DirectionUtils::offset(direction);
		const math::Coordinate neighbor{ wall.x + offset.x,
						 wall.y + offset.y };
		if (map.is_walkable(neighbor)) {
			return direction;
		}
	}
	return std::nullopt;
}

void TrapService::add_trap(const Map &map, const math::Coordinate &coordinate,
			   const TrapType type, const core::Direction direction)
{
	const GameConfig::TrapStats &stats = trap_stats(config_, type);

	Trap trap;
	trap.id = next_id_;
	++next_id_;
	trap.type = type;
	trap.position = { map.get_id(), coordinate };
	trap.direction = direction;
	trap.damage = stats.damage;
	trap.activation_seconds =
		static_cast<double>(stats.activation_ms) / 1000.0;
	trap.cooldown_seconds = static_cast<double>(stats.cooldown_ms) / 1000.0;
	traps_.push_back(trap);
}

std::vector<TrapDamageEvent>
TrapService::update(const std::chrono::duration<double> elapsed)
{
	std::vector<TrapDamageEvent> events;

	const double remaining_time = elapsed.count();
	if (!std::isfinite(remaining_time) || remaining_time <= 0.0) {
		return events;
	}

	for (Trap &trap : traps_) {
		advance_trap_timeline(trap, remaining_time, events);
	}

	return events;
}

void TrapService::advance_trap_timeline(Trap &trap, double remaining,
					std::vector<TrapDamageEvent> &events)
{
	while (remaining > 0.0) {
		const double phase_duration = trap.active ?
						      trap.cooldown_seconds :
						      trap.activation_seconds;
		const double until_transition = phase_duration - trap.timer;

		// Consumo el tiempo dentro de la fase actual.
		if (remaining < until_transition) {
			trap.timer += remaining;
			return;
		}

		remaining -= until_transition;
		trap.timer = 0.0;
		trap.active = !trap.active;

		// El daño sólo se dispara en la transición inactiva → activa.
		// Mientras la trampa permanece activa no vuelve a golpear.
		if (trap.active) {
			on_trap_activated(trap, events);
		}
	}
}

void TrapService::on_trap_activated(const Trap &trap,
				    std::vector<TrapDamageEvent> &events)
{
	for (Player *player : players_.all()) {
		if (player == nullptr ||
		    player->get_position().map_id != trap.position.map_id ||
		    !affects_player(trap, player->get_position().coordinate)) {
			continue;
		}
		apply_trap_damage(trap, *player, events);
	}
}

void TrapService::apply_trap_damage(const Trap &trap, Player &player,
				    std::vector<TrapDamageEvent> &events) const
{
	player.take_damage(trap.damage);

	// `take_damage` se invoca siempre, pero el evento sólo se
	// reporta si hubo daño efectivo.
	if (trap.damage > 0) {
		events.push_back(TrapDamageEvent{
			.trap_id = trap.id,
			.player_id = player.get_id(),
			.damage = trap.damage,
		});
	}
}

const std::vector<Trap> &TrapService::get_traps() const noexcept
{
	return traps_;
}

std::size_t TrapService::count() const noexcept
{
	return traps_.size();
}

const Trap *TrapService::find(const core::TrapId id) const noexcept
{
	// cppcheck-suppress useStlAlgorithm
	for (const Trap &candidate : traps_) {
		if (candidate.id == id) {
			return &candidate;
		}
	}
	return nullptr;
}

const Trap *
TrapService::find_at(const core::MapId map_id,
		     const math::Coordinate &coordinate) const noexcept
{
	// cppcheck-suppress useStlAlgorithm
	for (const Trap &candidate : traps_) {
		if (candidate.position.map_id == map_id &&
		    candidate.position.coordinate == coordinate) {
			return &candidate;
		}
	}
	return nullptr;
}
} // namespace application::dungeon
