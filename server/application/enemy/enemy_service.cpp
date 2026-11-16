//
// Creación, movimiento y estado interno de los enemigos.
//

#include "enemy_service.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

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
} // namespace

EnemyService::EnemyService(ports::IPlayerManager &players,
			   domain::world::World &world,
			   const domain::config::GameConfig *config)
	: players_(players)
	, world_(world)
	, ai_(config != nullptr ? config->enemy_ai :
				  domain::config::GameConfig::EnemyAI{})
	, stats_(config != nullptr ? config->enemies :
				     domain::config::GameConfig{}.enemies)
	, skull_(config != nullptr ? config->skull :
				     domain::config::GameConfig::SkullStats{})
	, frenzy_(config != nullptr ? config->frenzy :
				      domain::config::GameConfig::Frenzy{})
	, rng_(std::random_device{}())
{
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

	for (auto &[id, enemy] : enemies_) {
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

EnemyDamageResult EnemyService::damage_enemy(const core::EnemyId id,
					     const std::int32_t amount)
{
	EnemyDamageResult result;
	const auto found = enemies_.find(id);
	if (found == enemies_.end() || !found->second.alive) {
		return result;
	}

	Enemy &enemy = found->second;
	if (!enemy.can_be_killed()) {
		// La calavera recibe el impacto, pero no puede ser derrotada.
		result.hit = true;
		return result;
	}

	if (!enemy.apply_damage(amount)) {
		return result;
	}

	result.hit = true;
	if (enemy.alive) {
		return result;
	}

	result.killed = true;

	switch (enemy.kind) {
	case EnemyKind::Skeleton: {
		const auto *stats = stats_for(enemy.kind);
		enemy.die(stats != nullptr ? stats->revive_seconds : 0.0);
		break;
	}
	case EnemyKind::Orc: {
		const auto *stats = stats_for(enemy.kind);
		if (stats == nullptr || stats->drop_chance <= 0.0) {
			break;
		}

		std::uniform_real_distribution<double> probability(0.0, 1.0);
		if (probability(rng_) < stats->drop_chance) {
			result.gold = stats->gold_reward;
		}
		break;
	}
	case EnemyKind::VampireFemale:
	case EnemyKind::VampireMale: {
		enemy.die(0.0);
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

		if (!enemy.partner_id.has_value()) {
			break;
		}

		const auto partner = enemies_.find(*enemy.partner_id);
		if (partner == enemies_.end() || !partner->second.alive ||
		    !partner->second.is_vampire() || partner->second.frenzied) {
			break;
		}

		// Al morir uno de los vampiros, su pareja entra en frenesí.
		partner->second.frenzied = true;
		if (partner->second.kind == EnemyKind::VampireFemale) {
			partner->second.speed_multiplier *=
				frenzy_.female_speed_multiplier;
		} else {
			partner->second.damage = std::max<std::int32_t>(
				1, static_cast<std::int32_t>(std::lround(
					   static_cast<double>(
						   partner->second.damage) *
					   frenzy_.male_damage_multiplier)));
		}
		break;
	}
	case EnemyKind::Skull:
		break;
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

const domain::config::GameConfig::EnemyStats *
EnemyService::stats_for(const EnemyKind kind) const noexcept
{
	const auto found =
		stats_.find(std::string{ domain::enemy::Enemy::enemy_kind_id(kind) });
	if (found == stats_.end()) {
		return nullptr;
	}
	return &found->second;
}

bool EnemyService::has_skull(const domain::world::Map &map) const noexcept
{
	for (const auto &entry : enemies_) {
		if (entry.second.position.map_id == map.get_id() &&
		    entry.second.kind == EnemyKind::Skull) {
			return true;
		}
	}
	return false;
}

std::vector<EnemyService::EnemyKind>
EnemyService::group_options(const domain::world::Map &map) const
{
	std::vector<EnemyKind> options;
	const int level = map.get_cavern_level();

	if (const auto *stats = stats_for(EnemyKind::Skeleton);
	    stats != nullptr && stats->spawn_weight > 0 &&
	    stats->min_cavern_level <= level) {
		options.push_back(EnemyKind::Skeleton);
	}

	if (const auto *stats = stats_for(EnemyKind::Orc);
	    stats != nullptr && stats->spawn_weight > 0 &&
	    stats->min_cavern_level <= level) {
		options.push_back(EnemyKind::Orc);
	}

	const auto *female = stats_for(EnemyKind::VampireFemale);
	const auto *male = stats_for(EnemyKind::VampireMale);
	if (female != nullptr && male != nullptr &&
	    std::max(female->spawn_weight, male->spawn_weight) > 0 &&
	    std::max(female->min_cavern_level, male->min_cavern_level) <=
		    level) {
		options.push_back(EnemyKind::VampireFemale);
	}

	if (skull_.spawn_weight > 0 && skull_.min_cavern_level <= level &&
	    !has_skull(map)) {
		options.push_back(EnemyKind::Skull);
	}

	return options;
}

std::vector<EnemyService::EnemyKind>
EnemyService::group_members(const EnemyKind group) const
{
	switch (group) {
	case EnemyKind::Skeleton:
		return { EnemyKind::Skeleton };
	case EnemyKind::Orc: {
		const auto *stats = stats_for(EnemyKind::Orc);
		if (stats == nullptr) {
			return {};
		}
		const std::int32_t min_group =
			std::max<std::int32_t>(1, stats->min_group);
		const std::int32_t max_group =
			std::max(min_group, stats->max_group);
		std::uniform_int_distribution<std::int32_t> count(min_group,
								  max_group);
		return std::vector<EnemyKind>(
			static_cast<std::size_t>(count(rng_)), EnemyKind::Orc);
	}
	case EnemyKind::VampireFemale:
		return { EnemyKind::VampireFemale, EnemyKind::VampireMale };
	case EnemyKind::VampireMale:
		return { EnemyKind::VampireMale, EnemyKind::VampireFemale };
	case EnemyKind::Skull:
		return { EnemyKind::Skull };
	}
	return {};
}

domain::enemy::Enemy
EnemyService::make_enemy(const EnemyKind kind,
			 const domain::world::MapPosition position)
{
	Enemy enemy;
	enemy.id = core::EnemyId{ next_id_++ };
	enemy.kind = kind;
	enemy.position = position;

	if (kind == EnemyKind::Skull) {
		const bool green = (rng_() % 2U) == 0U;

		enemy.max_health = skull_.health;
		enemy.health = skull_.health;

		if (green) {
			enemy.flame = domain::enemy::FlameType::Green;
			enemy.damage = skull_.damage_flame_green;
			enemy.speed_multiplier = skull_.speed_flame_green;
		} else {
			enemy.flame = domain::enemy::FlameType::Blue;
			enemy.damage = skull_.damage_flame_blue;
			enemy.speed_multiplier = skull_.speed_flame_blue;
		}

		return enemy;
	}

	const auto *stats = stats_for(kind);
	if (stats == nullptr) {
		enemy.max_health = 1;
		enemy.health = 1;
		enemy.damage = 0;
		return enemy;
	}

	enemy.max_health = stats->health;
	enemy.health = stats->health;
	enemy.damage = stats->damage;
	enemy.speed_multiplier = stats->speed_multiplier;
	return enemy;
}

void EnemyService::spawn_in_zone(domain::world::Map &map,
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

		const EnemyKind kind = select_group_kind(options);
		if (kind == EnemyKind::Skull && has_skull(map)) {
			continue;
		}

		auto candidates = available_tiles(map, zone);
		if (candidates.empty()) {
			return;
		}

		sort_by_distance(candidates);
		spawn_group(map, kind, candidates);
	}
}

domain::enemy::EnemyKind
EnemyService::select_group_kind(const std::vector<EnemyKind> &options)
{
	std::vector<double> weights;
	for (const EnemyKind kind : options) {
		double weight = 0.0;
		if (kind == EnemyKind::Skull) {
			weight = skull_.spawn_weight;
		} else {
			const auto *stats = stats_for(kind);
			if (stats != nullptr) {
				weight = stats->spawn_weight;
			}
		}
		weights.push_back(weight);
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
			       const EnemyKind kind,
			       const std::vector<math::Coordinate> &candidates)
{
	const auto members = group_members(kind);

	if (members.empty()) {
		return;
	}

	if (kind == EnemyKind::VampireFemale) {
		if (candidates.size() < 2) {
			return;
		}

		Enemy female = make_enemy(EnemyKind::VampireFemale,
					  { map.get_id(), candidates[0] });
		Enemy male = make_enemy(EnemyKind::VampireMale,
					{ map.get_id(), candidates[1] });

		female.partner_id = male.id;
		male.partner_id = female.id;

		enemies_.insert_or_assign(female.id, female);
		enemies_.insert_or_assign(male.id, male);
		return;
	}

	const std::size_t count = std::min(members.size(), candidates.size());
	for (std::size_t i = 0; i < count; ++i) {
		Enemy enemy =
			make_enemy(members[i], { map.get_id(), candidates[i] });
		enemies_.insert_or_assign(enemy.id, enemy);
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
		    player->get_position().coordinate == coordinate) {
			return true;
		}
	}

	for (const auto &entry : enemies_) {
		if (entry.second.position.map_id == map.get_id() &&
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
		} else {
			next.y += sign_of(dy);
		}
	} else {
		// Avanzo en cualquiera de las 4 posiciones.
		const auto direction = static_cast<core::Direction>(rng_() % 4);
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
	for (auto &[id, enemy] : enemies_) {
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
