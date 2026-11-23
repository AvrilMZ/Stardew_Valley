//
// Creación, movimiento y estado interno de los enemigos.
//

#include "enemy_service.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

#include "behaviors/i_enemy_behavior.h"
#include "behaviors/orc_behavior.h"
#include "behaviors/skeleton_behavior.h"
#include "behaviors/skull_behavior.h"
#include "behaviors/vampire_behavior.h"
#include "common/config.h"

namespace
{
constexpr std::array<core::Direction, 4> ALL_DIRECTIONS{
	core::Direction::North, core::Direction::South, core::Direction::East,
	core::Direction::West
};

[[nodiscard]] core::Direction
opposite_direction(const core::Direction direction) noexcept
{
	switch (direction) {
	case core::Direction::North:
		return core::Direction::South;
	case core::Direction::South:
		return core::Direction::North;
	case core::Direction::East:
		return core::Direction::West;
	case core::Direction::West:
		return core::Direction::East;
	}
	return core::Direction::South;
}

[[nodiscard]] bool can_step(const domain::world::Map &map,
			    const math::Coordinate units,
			    const core::Direction direction) noexcept
{
	const math::Coordinate offset = core::DirectionUtils::offset(direction);
	return map.is_area_walkable(
		math::Coordinate{ units.x + offset.x, units.y + offset.y });
}
} // namespace

namespace application::enemy
{
constexpr std::size_t MAX_STEPS_PER_UPDATE = 256;

EnemyService::EnemyService(player::PlayerManager &players,
			   domain::world::World &world,
			   const domain::config::GameConfig *config)
	: players_(players)
	, nearest_player_service_(players_)
	, world_(world)
	, ai_(config != nullptr ? config->enemy_ai :
				  domain::config::GameConfig::EnemyAI{})
	, rng_(std::random_device{}())
	, spawner_(players_, world_, ai_, behaviors_, behavior_by_kind_,
		   enemies_, rng_, next_id_, next_group_id_)
{
	domain::config::GameConfig defaults;
	const domain::config::GameConfig &values = config != nullptr ? *config :
								       defaults;

	add_behavior(std::make_unique<SkeletonBehavior>(
		stats_or(values, "skeleton")));
	add_behavior(std::make_unique<OrcBehavior>(stats_or(values, "orc")));

	// La pareja de vampiros necesita ambas configuraciones para aparecer.
	const auto female = values.enemies.find("vampire_female");
	const auto male = values.enemies.find("vampire_male");
	const bool vampires_configured = female != values.enemies.end() &&
					 male != values.enemies.end();
	const bool vampires_enabled = vampires_configured &&
				      std::max(female->second.spawn_weight,
					       male->second.spawn_weight) > 0;
	const std::int32_t vampire_level =
		vampires_configured ? std::max(female->second.min_cavern_level,
					       male->second.min_cavern_level) :
				      0;
	const std::int32_t female_weight =
		vampires_configured ? female->second.spawn_weight : 0;

	add_behavior(std::make_unique<VampireBehavior>(
		EnemyKind::VampireFemale, stats_or(values, "vampire_female"),
		EnemyKind::VampireMale, values.frenzy, true,
		VampireSpawnConfig{
			.spawnable = vampires_enabled,
			.spawn_weight = female_weight,
			.min_cavern_level = vampire_level,
		}));
	add_behavior(std::make_unique<VampireBehavior>(
		EnemyKind::VampireMale, stats_or(values, "vampire_male"),
		EnemyKind::VampireFemale, values.frenzy, false,
		VampireSpawnConfig{}));

	add_behavior(std::make_unique<SkullBehavior>(values.skull));
}

domain::config::GameConfig::EnemyStats
EnemyService::stats_or(const domain::config::GameConfig &config,
		       const std::string_view &kind) const
{
	const auto found = config.enemies.find(std::string{ kind });
	if (found == config.enemies.end()) {
		return domain::config::GameConfig::EnemyStats{};
	}
	return found->second;
}

void EnemyService::add_behavior(std::unique_ptr<IEnemyBehavior> behavior)
{
	const IEnemyBehavior *raw = behavior.get();
	behavior_by_kind_[raw->kind()] = raw;
	behaviors_.push_back(std::move(behavior));
}

void EnemyService::advance_day()
{
	spawn_enemies();
}

void EnemyService::spawn_enemies()
{
	enemies_.clear();
	move_accumulators_.clear();
	wounded_players_.clear();
	spawner_.spawn_enemies();
}

void EnemyService::update(const std::chrono::duration<double> dt)
{
	const double seconds = dt.count();
	if (seconds <= 0.0) {
		return;
	}

	update_wounded_players();

	// cppcheck-suppress unassignedVariable
	for (auto &[id, enemy] : enemies_) {
		enemy.set_hurt_remaining(
			std::max(0.0, enemy.get_hurt_remaining() - seconds));
		enemy.set_attack_remaining(
			std::max(0.0, enemy.get_attack_remaining() - seconds));
		if (!enemy.is_alive()) {
			// Descarto el avance pendiente para que no se mueva de
			// golpe al revivir.
			move_accumulators_[id] = 0.0;
			if (enemy.get_revive_remaining() <= 0.0) {
				continue;
			}

			enemy.set_revive_remaining(
				enemy.get_revive_remaining() - seconds);
			if (enemy.get_revive_remaining() <= 0.0) {
				enemy.revive();
			}
			continue;
		}

		domain::world::Map *map =
			world_.find_map(enemy.get_position().map_id);
		if (map == nullptr || enemy.get_speed_multiplier() <= 0.0) {
			enemy.set_moving(false);
			continue;
		}

		double &accumulator = move_accumulators_[id];
		// El acumulador trabaja en unidades para que el enemigo avance
		// igual que el jugador.
		accumulator += seconds * UNITS_PER_TILE *
			       ai_.move_speed_tiles_per_second *
			       enemy.get_speed_multiplier();
		enemy.set_moving(true);

		std::size_t steps = 0;
		while (accumulator >= 1.0 && steps < MAX_STEPS_PER_UPDATE) {
			if (!move_enemy(enemy, *map)) {
				accumulator = 0.0;
				enemy.set_moving(false);
				break;
			}
			accumulator -= 1.0;
			++steps;
		}
	}
}

domain::enemy::AttackOutcome
EnemyService::damage_enemy(const core::EnemyId id, const std::int32_t amount)
{
	domain::enemy::AttackOutcome result;
	const auto found = enemies_.find(id);
	if (found == enemies_.end() || !found->second.is_alive()) {
		return result;
	}

	domain::enemy::Enemy &enemy = found->second;
	const IEnemyBehavior *behavior = behavior_for(enemy.get_kind());
	const bool killable = behavior != nullptr ? behavior->can_be_killed() :
						    enemy.can_be_killed();
	if (!killable) {
		// La calavera recibe el impacto, pero no puede ser derrotada.
		result.hit = true;
		return result;
	}

	const std::int32_t health_before = enemy.get_health();
	if (!enemy.apply_damage(amount)) {
		return result;
	}

	result.hit = true;
	result.damage_dealt =
		std::max<std::int32_t>(0, health_before - enemy.get_health());
	if (enemy.is_alive()) {
		return result;
	}

	result.target_died = true;

	if (behavior == nullptr) {
		enemy.die(0.0);
		return result;
	}

	const domain::enemy::DeathResolution outcome =
		behavior->death_effect(rng_);
	result.gold_reward = outcome.gold_reward;
	enemy.die(outcome.revive_seconds);

	if (outcome.request_blood_effect) {
		// Si ya hay un jugador gravemente herido cerca, la sangre cae
		// en ese momento y el vampiro queda a la espera de revivir.
		for (const domain::player::Player *player : players_.all()) {
			if (player == nullptr ||
			    player->get_position().map_id !=
				    enemy.get_position().map_id ||
			    !is_gravely_wounded(*player) ||
			    enemy.get_position().coordinate.distance_to(
				    player->get_position().coordinate) >
				    ai_.blood_radius) {
				continue;
			}
			trigger_blood(player->get_position());
		}
	}

	if (outcome.frenzy_partner && enemy.get_partner_id().has_value()) {
		const auto partner = enemies_.find(*enemy.get_partner_id());
		if (partner != enemies_.end() && partner->second.is_alive() &&
		    !partner->second.is_frenzied()) {
			partner->second.set_frenzied(true);
			if (const IEnemyBehavior *partner_behavior =
				    behavior_for(partner->second.get_kind());
			    partner_behavior != nullptr) {
				partner_behavior->apply_frenzy(partner->second);
			}
		}
	}

	return result;
}

void EnemyService::start_attack(const core::EnemyId id)
{
	const auto found = enemies_.find(id);
	if (found == enemies_.end()) {
		return;
	}
	found->second.start_attack();
}

void EnemyService::notify_player_gravely_wounded(const core::PlayerId player_id)
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return;
	}

	wounded_players_.insert(player_id);
	trigger_blood(player->get_position());
}

const domain::enemy::Enemy *
EnemyService::find(const core::EnemyId id) const noexcept
{
	const auto found = enemies_.find(id);
	return found == enemies_.end() ? nullptr : &found->second;
}

std::vector<const domain::enemy::Enemy *> EnemyService::all() const
{
	std::vector<const domain::enemy::Enemy *> result;
	result.reserve(enemies_.size());
	for (const auto &entry : enemies_) {
		// cppcheck-suppress useStlAlgorithm
		result.push_back(&entry.second);
	}
	return result;
}

std::vector<const domain::enemy::Enemy *>
EnemyService::in_map(const core::MapId map_id) const
{
	std::vector<const domain::enemy::Enemy *> result;
	for (const auto &entry : enemies_) {
		if (entry.second.get_position().map_id == map_id) {
			result.push_back(&entry.second);
		}
	}
	return result;
}

std::size_t EnemyService::count() const noexcept
{
	return enemies_.size();
}

const IEnemyBehavior *
EnemyService::behavior_for(const EnemyKind kind) const noexcept
{
	const auto found = behavior_by_kind_.find(kind);
	return found == behavior_by_kind_.end() ? nullptr : found->second;
}

bool EnemyService::move_enemy(domain::enemy::Enemy &enemy,
			      const domain::world::Map &map) const
{
	const math::Coordinate units = enemy.get_units();
	const bool at_tile_start = is_at_tile_start(units);
	const math::Coordinate current = enemy.get_position().coordinate;
	const auto *target = nearest_player_service_.find_nearest(
		enemy.get_position(), units, ai_.aggro_radius);

	// Si ya tiene alcance, deja de avanzar para atacar.
	if (is_in_attack_range(enemy, target)) {
		return false;
	}

	if (at_tile_start &&
	    !pick_direction_at_tile_start(enemy, map, units, current, target)) {
		// Ninguna dirección transitable
		return false;
	}

	// Avance de un paso en la dirección actual.
	if (try_step(enemy, map, units, enemy.get_direction())) {
		return true;
	}

	// Un obstáculo dinámico puede bloquear a mitad de tile: se retrocede
	// al inicio del tile para reelegir dirección en el próximo tick.
	if (!at_tile_start && try_reverse_to_tile_start(enemy, map, units)) {
		return true;
	}

	return false;
}

bool EnemyService::is_at_tile_start(const math::Coordinate &units) const
{
	return units.x % UNITS_PER_TILE == 0 && units.y % UNITS_PER_TILE == 0;
}

bool EnemyService::is_in_attack_range(const domain::enemy::Enemy &enemy,
				      const domain::player::Player *target) const
{
	// Sin objetivo, o sin daño, el enemigo no tiene motivo para detenerse.
	if (target == nullptr || enemy.get_damage() <= 0) {
		return false;
	}

	const double distance_tiles =
		enemy.get_units().distance_to(target->get_units()) /
		static_cast<double>(UNITS_PER_TILE);
	return distance_tiles <= ai_.attack_radius;
}

bool EnemyService::pick_direction_at_tile_start(
	domain::enemy::Enemy &enemy, const domain::world::Map &map,
	const math::Coordinate &units, const math::Coordinate &current,
	const domain::player::Player *target) const
{
	std::array<core::Direction, 4> candidates{};
	std::size_t candidate_count = 0;

	if (target != nullptr) {
		candidates = build_chase_candidates(
			current, target->get_position().coordinate);
		candidate_count = candidates.size();
	} else {
		// Sin jugador cerca avanzo una posicion aleatoria
		candidates[candidate_count++] =
			ALL_DIRECTIONS[rng_() % ALL_DIRECTIONS.size()];
	}

	// Primera candidata transitable gana.
	for (std::size_t i = 0; i < candidate_count; ++i) {
		if (!can_step(map, units, candidates[i])) {
			continue;
		}
		enemy.set_direction(candidates[i]);
		return true;
	}
	return false;
}

std::array<core::Direction, 4>
EnemyService::build_chase_candidates(const math::Coordinate &current,
				     const math::Coordinate &player) const
{
	const int dx = player.x - current.x;
	const int dy = player.y - current.y;

	// Direcciones "hacia" y "lejos" del jugador en cada eje.
	const core::Direction towards_x = dx > 0 ? core::Direction::East :
						   core::Direction::West;
	const core::Direction towards_y = dy > 0 ? core::Direction::South :
						   core::Direction::North;
	const core::Direction away_x = dx > 0 ? core::Direction::West :
						core::Direction::East;
	const core::Direction away_y = dy > 0 ? core::Direction::North :
						core::Direction::South;

	// Avanzo el eje más lejano al jugador.
	// Si el camino está bloqueado, las direcciones 'away_' permiten rodear.
	if (std::abs(dx) >= std::abs(dy)) {
		return { towards_x, towards_y, away_x, away_y };
	}
	return { towards_y, towards_x, away_y, away_x };
}

bool EnemyService::try_step(domain::enemy::Enemy &enemy,
			    const domain::world::Map &map,
			    const math::Coordinate &units,
			    const core::Direction direction) const
{
	if (!can_step(map, units, direction)) {
		return false;
	}
	const math::Coordinate offset = core::DirectionUtils::offset(direction);
	enemy.set_units(
		math::Coordinate{ units.x + offset.x, units.y + offset.y });
	return true;
}

bool EnemyService::try_reverse_to_tile_start(domain::enemy::Enemy &enemy,
					     const domain::world::Map &map,
					     const math::Coordinate &units) const
{
	const core::Direction reverse =
		::opposite_direction(enemy.get_direction());
	const math::Coordinate offset = core::DirectionUtils::offset(reverse);
	const math::Coordinate next{ units.x + offset.x, units.y + offset.y };

	// El retroceso debe caer en una coordenada no negativa y transitable.
	if (next.x < 0 || next.y < 0) {
		return false;
	}
	if (!map.is_walkable(math::Coordinate{ next.x / UNITS_PER_TILE,
					       next.y / UNITS_PER_TILE })) {
		return false;
	}

	enemy.set_direction(reverse);
	enemy.set_units(next);
	return true;
}

void EnemyService::update_wounded_players()
{
	for (const domain::player::Player *player : players_.all()) {
		if (player == nullptr) {
			continue;
		}

		if (!is_gravely_wounded(*player)) {
			wounded_players_.erase(player->get_id());
			continue;
		}

		if (wounded_players_.insert(player->get_id()).second) {
			trigger_blood(player->get_position());
		}
	}
}

bool EnemyService::is_gravely_wounded(
	const domain::player::Player &player) const noexcept
{
	// Verifico si la vida del jugador es menor al porcentaje considerado grave.
	const int grave_health = static_cast<int>(
		std::lround(static_cast<double>(player.get_max_health()) *
			    ai_.grave_health_fraction));
	return player.is_unconscious() || player.get_health() <= grave_health;
}

void EnemyService::trigger_blood(const domain::world::MapPosition &position)
{
	for (auto &entry : enemies_) {
		domain::enemy::Enemy &enemy = entry.second;
		if (enemy.is_alive() || !enemy.is_vampire() ||
		    enemy.get_position().map_id != position.map_id ||
		    enemy.get_revive_remaining() > 0.0) {
			continue;
		}

		if (enemy.get_position().coordinate.distance_to(
			    position.coordinate) > ai_.blood_radius) {
			continue;
		}

		if (ai_.blood_revive_seconds <= 0.0) {
			enemy.revive();
		} else {
			enemy.set_revive_remaining(ai_.blood_revive_seconds);
		}
	}
}
} // namespace application::enemy
