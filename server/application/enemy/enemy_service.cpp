//
// Creación, movimiento y estado interno de los enemigos.
//

#include "enemy_service.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include "behaviors/i_enemy_behavior.h"
#include "behaviors/orc_behavior.h"
#include "behaviors/skeleton_behavior.h"
#include "behaviors/skull_behavior.h"
#include "behaviors/vampire_behavior.h"

namespace application::enemy
{
namespace
{
constexpr std::size_t MAX_STEPS_PER_UPDATE = 256;

[[nodiscard]] int sign_of(const int value) noexcept
{
	if (value > 0) {
		return 1;
	}
	if (value < 0) {
		return -1;
	}
	return 0;
}

[[nodiscard]] domain::config::GameConfig::EnemyStats
stats_or(const domain::config::GameConfig &config, const std::string_view &kind)
{
	const auto found = config.enemies.find(std::string{ kind });
	if (found == config.enemies.end()) {
		return domain::config::GameConfig::EnemyStats{};
	}
	return found->second;
}
} // namespace

EnemyService::EnemyService(player::PlayerManager &players,
			   domain::world::World &world,
			   const domain::config::GameConfig *config)
	: players_(players)
	, world_(world)
	, ai_(config != nullptr ? config->enemy_ai :
				  domain::config::GameConfig::EnemyAI{})
	, rng_(std::random_device{}())
{
	domain::config::GameConfig defaults;
	const domain::config::GameConfig &values = config != nullptr ? *config :
								       defaults;

	auto add_behavior = [this](std::unique_ptr<IEnemyBehavior> behavior) {
		const IEnemyBehavior *raw = behavior.get();
		behavior_by_kind_[raw->kind()] = raw;
		behaviors_.push_back(std::move(behavior));
	};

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

void EnemyService::advance_day()
{
	spawn_enemies();
}

void EnemyService::spawn_enemies()
{
	enemies_.clear();
	move_accumulators_.clear();
	wounded_players_.clear();

	for (domain::world::Map *map : world_.all_maps()) {
		spawn_in_map(*map);
	}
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
		enemy.hurt_remaining =
			std::max(0.0, enemy.hurt_remaining - seconds);
		if (!enemy.alive) {
			if (enemy.revive_remaining <= 0.0) {
				continue;
			}

			enemy.revive_remaining -= seconds;
			if (enemy.revive_remaining <= 0.0) {
				enemy.revive();
			}
			continue;
		}

		domain::world::Map *map =
			world_.find_map(enemy.position.map_id);
		if (map == nullptr || enemy.speed_multiplier <= 0.0) {
			continue;
		}

		double &accumulator = move_accumulators_[id];
		accumulator += seconds * ai_.move_speed_tiles_per_second *
			       enemy.speed_multiplier;

		std::size_t steps = 0;
		while (accumulator >= 1.0 && steps < MAX_STEPS_PER_UPDATE) {
			move_enemy(enemy, *map);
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
	if (found == enemies_.end() || !found->second.alive) {
		return result;
	}

	Enemy &enemy = found->second;
	const IEnemyBehavior *behavior = behavior_for(enemy.kind);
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
	if (enemy.alive) {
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
				    enemy.position.map_id ||
			    !is_gravely_wounded(*player) ||
			    enemy.position.coordinate.distance_to(
				    player->get_position().coordinate) >
				    ai_.blood_radius) {
				continue;
			}
			trigger_blood(player->get_position());
		}
	}

	if (outcome.frenzy_partner && enemy.partner_id.has_value()) {
		const auto partner = enemies_.find(*enemy.partner_id);
		if (partner != enemies_.end() && partner->second.alive &&
		    !partner->second.frenzied) {
			partner->second.frenzied = true;
			if (const IEnemyBehavior *partner_behavior =
				    behavior_for(partner->second.kind);
			    partner_behavior != nullptr) {
				partner_behavior->apply_frenzy(partner->second);
			}
		}
	}

	return result;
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
	std::vector<const Enemy *> result;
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
	std::vector<const Enemy *> result;
	for (const auto &entry : enemies_) {
		if (entry.second.position.map_id == map_id) {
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

bool EnemyService::has_enemy_kind(const domain::world::Map &map,
				  const EnemyKind kind) const noexcept
{
	for (const auto &entry : enemies_) {
		if (entry.second.position.map_id == map.get_id() &&
		    // cppcheck-suppress useStlAlgorithm
		    entry.second.kind == kind) {
			return true;
		}
	}
	return false;
}

std::vector<const IEnemyBehavior *>
EnemyService::group_options(const domain::world::Map &map) const
{
	std::vector<const IEnemyBehavior *> options;
	const int level = map.get_cavern_level();

	for (const auto &behavior : behaviors_) {
		if (behavior == nullptr || !behavior->is_group_leader() ||
		    behavior->spawn_weight() <= 0) {
			continue;
		}

		if (!behavior->can_spawn(
			    level, has_enemy_kind(map, behavior->kind()))) {
			continue;
		}

		options.push_back(behavior.get());
	}

	return options;
}

domain::enemy::Enemy
EnemyService::make_enemy(const EnemyKind kind,
			 const domain::world::MapPosition position)
{
	Enemy enemy;
	enemy.id = ++next_id_;
	enemy.kind = kind;
	enemy.position = position;

	const IEnemyBehavior *behavior = behavior_for(kind);
	if (behavior == nullptr) {
		enemy.max_health = 1;
		enemy.health = 1;
		enemy.damage = 0;
		return enemy;
	}

	behavior->configure(enemy, rng_);
	return enemy;
}

void EnemyService::spawn_in_zone(const domain::world::Map &map,
				 const domain::world::SpawnZone &zone)
{
	if (zone.type != domain::world::SpawnZoneType::Monsters) {
		return;
	}

	for (std::uint32_t group = 0; group < ai_.groups_per_zone; ++group) {
		const auto options = group_options(map);
		if (options.empty()) {
			return;
		}

		const IEnemyBehavior *behavior = select_group(options);
		if (behavior == nullptr) {
			continue;
		}

		auto candidates = available_tiles(map, zone);
		if (candidates.empty()) {
			return;
		}

		sort_by_distance(candidates);
		spawn_group(map, *behavior, candidates);
	}
}

const IEnemyBehavior *
EnemyService::select_group(const std::vector<const IEnemyBehavior *> &options)
{
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const IEnemyBehavior *behavior : options) {
		// cppcheck-suppress useStlAlgorithm
		weights.push_back(
			behavior != nullptr ?
				static_cast<double>(std::max<std::int32_t>(
					0, behavior->spawn_weight())) :
				0.0);
	}

	std::discrete_distribution<std::size_t> distribution(weights.begin(),
							     weights.end());
	return options[distribution(rng_)];
}

void EnemyService::sort_by_distance(std::vector<math::Coordinate> &candidates)
{
	const auto initial_position = candidates.front();
	std::ranges::sort(candidates, [&initial_position](const auto &left,
							  const auto &right) {
		return left.distance_to(initial_position) <
		       right.distance_to(initial_position);
	});
}

void EnemyService::spawn_group(const domain::world::Map &map,
			       const IEnemyBehavior &behavior,
			       const std::vector<math::Coordinate> &candidates)
{
	const auto members = behavior.group_members(rng_);
	if (members.empty() || candidates.empty()) {
		return;
	}

	if (members.size() > candidates.size() &&
	    behavior.requires_full_group()) {
		// Algunos grupos, como la pareja de vampiros, no pueden
		// aparecer incompletos.
		return;
	}

	const std::size_t count = std::min(members.size(), candidates.size());
	std::vector<Enemy> group;
	group.reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		group.push_back(make_enemy(members[i],
					   { map.get_id(), candidates[i] }));
	}

	// Todos los integrantes comparten un id de grupo
	// Sirve para "matar 4 orcos del mismo grupo" del centro comunitario.
	if (!group.empty()) {
		for (Enemy &enemy : group) {
			enemy.group_id = ++next_group_id_;
		}
	}

	behavior.link_group(group);
	for (Enemy &enemy : group) {
		enemies_.insert_or_assign(enemy.id, std::move(enemy));
	}
}

void EnemyService::spawn_in_map(domain::world::Map &map)
{
	if (map.get_type() != domain::world::MapType::Cavern) {
		return;
	}

	for (const domain::world::SpawnZone &zone : map.get_spawn_zones()) {
		spawn_in_zone(map, zone);
	}
}

std::vector<math::Coordinate>
EnemyService::available_tiles(const domain::world::Map &map,
			      const domain::world::SpawnZone &zone) const
{
	std::vector<math::Coordinate> result;
	for (int y = zone.origin.y; y < zone.origin.y + zone.height; ++y) {
		for (int x = zone.origin.x; x < zone.origin.x + zone.width;
		     ++x) {
			const math::Coordinate coordinate{ x, y };
			if (zone.contains(coordinate) &&
			    map.is_walkable(coordinate) &&
			    !is_occupied(coordinate, map)) {
				result.push_back(coordinate);
			}
		}
	}
	return result;
}

bool EnemyService::is_occupied(const math::Coordinate &coordinate,
			       const domain::world::Map &map) const
{
	for (const domain::player::Player *player : players_.all()) {
		if (player != nullptr &&
		    player->get_position().map_id == map.get_id() &&
		    // cppcheck-suppress useStlAlgorithm
		    player->get_position().coordinate == coordinate) {
			return true;
		}
	}

	for (const auto &entry : enemies_) {
		if (entry.second.position.map_id == map.get_id() &&
		    // cppcheck-suppress useStlAlgorithm
		    entry.second.position.coordinate == coordinate) {
			return true;
		}
	}

	return false;
}

void EnemyService::move_enemy(Enemy &enemy, const domain::world::Map &map) const
{
	const auto current = enemy.position.coordinate;
	auto next = current;

	if (const auto *target = nearest_player(enemy)) {
		const auto &player = target->get_position().coordinate;
		const int dx = player.x - current.x;
		const int dy = player.y - current.y;

		if (dx == 0 && dy == 0) {
			return;
		}

		// Recorta primero el eje cartesiano más lejano al jugador.
		if (std::abs(dx) >= std::abs(dy)) {
			next.x += sign_of(dx);
			enemy.direction = dx > 0 ? core::Direction::East :
						   core::Direction::West;
		} else {
			next.y += sign_of(dy);
			enemy.direction = dy > 0 ? core::Direction::South :
						   core::Direction::North;
		}
	} else {
		// Avanzo en cualquiera de las 4 posiciones.
		const auto direction = static_cast<core::Direction>(rng_() % 4);
		enemy.direction = direction;
		const auto offset = core::DirectionUtils::offset(direction);

		next.x += offset.x;
		next.y += offset.y;
	}

	if (map.in_bounds(next)) {
		enemy.position.coordinate = next;
	}
}

const domain::player::Player *
EnemyService::nearest_player(const Enemy &enemy) const
{
	const domain::player::Player *nearest = nullptr;
	double best_distance = ai_.aggro_radius;

	for (const domain::player::Player *player : players_.all()) {
		if (player == nullptr || !player->can_act() ||
		    player->get_position().map_id != enemy.position.map_id) {
			continue;
		}

		const double distance = enemy.position.coordinate.distance_to(
			player->get_position().coordinate);
		if (distance <= best_distance) {
			best_distance = distance;
			nearest = player;
		}
	}

	return nearest;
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
		Enemy &enemy = entry.second;
		if (enemy.alive || !enemy.is_vampire() ||
		    enemy.position.map_id != position.map_id ||
		    enemy.revive_remaining > 0.0) {
			continue;
		}

		if (enemy.position.coordinate.distance_to(position.coordinate) >
		    ai_.blood_radius) {
			continue;
		}

		if (ai_.blood_revive_seconds <= 0.0) {
			enemy.revive();
		} else {
			enemy.revive_remaining = ai_.blood_revive_seconds;
		}
	}
}
} // namespace application::enemy
