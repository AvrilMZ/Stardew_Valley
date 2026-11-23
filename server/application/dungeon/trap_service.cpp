#include "server/application/dungeon/trap_service.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#include "server/domain/player/player.h"
#include "../../domain/world/map/map.h"
#include "../../domain/world/map/map_element.h"
#include "../../domain/world/map/tile.h"

namespace application::dungeon
{
namespace
{
const char *trap_name(const TrapType type) noexcept
{
	if (type == TrapType::FloorSpikes) {
		return "spikes";
	}
	return "flamethrower";
}

const domain::config::GameConfig::TrapStats *
trap_stats(const domain::config::GameConfig &config, const TrapType type)
{
	const auto stats = config.traps.find(trap_name(type));
	if (stats == config.traps.end()) {
		return nullptr;
	}
	return &stats->second;
}

const domain::config::GameConfig::TrapStats &
require_trap_stats(const domain::config::GameConfig &config,
		   const TrapType type)
{
	const domain::config::GameConfig::TrapStats *stats =
		trap_stats(config, type);
	if (stats == nullptr) {
		throw std::invalid_argument("Missing configuration for trap '" +
					    std::string{ trap_name(type) } +
					    "'");
	}
	return *stats;
}

bool affects_player(const Trap &trap,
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
} // namespace

TrapService::TrapService(player::PlayerManager &players,
			 domain::world::World &world,
			 const domain::config::GameConfig *config)
	: players_(players)
	, world_(world)
	, config_(config != nullptr ? *config : domain::config::GameConfig{})
	, rng_(std::random_device{}())
{
}

void TrapService::spawn_traps()
{
	traps_.clear();
	next_id_ = core::TrapId{ 1 };

	for (const domain::world::Map *map : world_.all_maps()) {
		if (map != nullptr &&
		    map->get_type() == domain::world::MapType::Cavern) {
			spawn_in_map(*map);
		}
	}
}

void TrapService::spawn_in_map(const domain::world::Map &map)
{
	const double floor_chance =
		require_trap_stats(config_, TrapType::FloorSpikes).spawn_chance;
	const double wall_chance =
		require_trap_stats(config_, TrapType::WallFlamethrower)
			.spawn_chance;

	std::uniform_real_distribution<double> probability(0.0, 1.0);

	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			const math::Coordinate coordinate{ x, y };
			const domain::world::Tile *tile =
				map.tile_at(coordinate);
			if (tile != nullptr && tile->properties.spawn_zone &&
			    map.is_walkable(coordinate)) {
				if (floor_chance <= 0.0 ||
				    probability(rng_) >= floor_chance) {
					continue;
				}
				add_trap(map, coordinate,
					 TrapType::FloorSpikes);
			}
		}
	}

	for (const domain::world::MapElement &element : map.get_elements()) {
		if (element.type == domain::world::MapElementType::Wall &&
		    map.in_bounds(element.position) &&
		    find_at(map.get_id(), element.position) == nullptr) {
			if (wall_chance <= 0.0 ||
			    probability(rng_) >= wall_chance) {
				continue;
			}
			add_trap(map, element.position,
				 TrapType::WallFlamethrower);
		}
	}
}

void TrapService::add_trap(const domain::world::Map &map,
			   const math::Coordinate &coordinate,
			   const TrapType type)
{
	const domain::config::GameConfig::TrapStats &stats =
		require_trap_stats(config_, type);
	if (stats.damage <= 0 || stats.activation_ms == 0 ||
	    stats.cooldown_ms == 0) {
		throw std::invalid_argument(
			"Trap '" + std::string{ trap_name(type) } +
			"' must have positive damage, activation_ms, and cooldown_ms");
	}

	Trap trap;
	trap.id = next_id_;
	++next_id_;
	trap.type = type;
	trap.position = { map.get_id(), coordinate };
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
	for (domain::player::Player *player : players_.all()) {
		if (player == nullptr ||
		    player->get_position().map_id != trap.position.map_id ||
		    !affects_player(trap, player->get_position().coordinate)) {
			continue;
		}
		apply_trap_damage(trap, *player, events);
	}
}

void TrapService::apply_trap_damage(const Trap &trap,
				    domain::player::Player &player,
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
	const auto trap =
		std::ranges::find_if(traps_, [id](const Trap &candidate) {
			return candidate.id == id;
		});
	if (trap == traps_.end()) {
		return nullptr;
	}
	return &(*trap);
}

const Trap *
TrapService::find_at(const core::MapId map_id,
		     const math::Coordinate &coordinate) const noexcept
{
	const auto trap = std::ranges::find_if(
		traps_, [map_id, &coordinate](const Trap &candidate) {
			return candidate.position.map_id == map_id &&
			       candidate.position.coordinate == coordinate;
		});
	if (trap == traps_.end()) {
		return nullptr;
	}
	return &(*trap);
}
} // namespace application::dungeon
