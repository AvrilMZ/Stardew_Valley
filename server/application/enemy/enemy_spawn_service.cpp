#include "enemy_spawn_service.h"

#include <algorithm>

namespace application::enemy
{
EnemySpawnService::EnemySpawnService(
	player::PlayerManager &players, domain::world::World &world,
	const domain::config::GameConfig::EnemyAI &ai,
	const std::vector<std::unique_ptr<IEnemyBehavior> > &behaviors,
	const std::unordered_map<EnemyKind, const IEnemyBehavior *>
		&behavior_by_kind,
	std::unordered_map<core::EnemyId, domain::enemy::Enemy> &enemies,
	std::mt19937 &rng, core::EnemyId &next_id,
	core::EnemyGroupId &next_group_id)
	: players_(players)
	, world_(world)
	, ai_(ai)
	, behaviors_(behaviors)
	, behavior_by_kind_(behavior_by_kind)
	, enemies_(enemies)
	, rng_(rng)
	, next_id_(next_id)
	, next_group_id_(next_group_id)
{
}

void EnemySpawnService::spawn_enemies()
{
	for (domain::world::Map *map : world_.all_maps()) {
		if (map != nullptr) {
			spawn_in_map(*map);
		}
	}
}

bool EnemySpawnService::has_enemy_kind(const domain::world::Map &map,
				       const EnemyKind kind) const noexcept
{
	for (const auto &entry : enemies_) {
		if (entry.second.get_position().map_id == map.get_id() &&
		    entry.second.get_kind() == kind) {
			return true;
		}
	}
	return false;
}

std::vector<const IEnemyBehavior *>
EnemySpawnService::group_options(const domain::world::Map &map) const
{
	std::vector<const IEnemyBehavior *> options;
	const int level = map.get_cavern_level();
	for (const auto &behavior : behaviors_) {
		if (behavior == nullptr || !behavior->is_group_leader() ||
		    behavior->spawn_weight() <= 0 ||
		    !behavior->can_spawn(
			    level, has_enemy_kind(map, behavior->kind()))) {
			continue;
		}
		options.push_back(behavior.get());
	}
	return options;
}

domain::enemy::Enemy
EnemySpawnService::make_enemy(const EnemyKind kind,
			      const domain::world::MapPosition position)
{
	domain::enemy::Enemy enemy;
	enemy.set_id(++next_id_);
	enemy.set_kind(kind);
	enemy.set_position(position);

	const auto behavior = behavior_by_kind_.find(kind);
	if (behavior == behavior_by_kind_.end() ||
	    behavior->second == nullptr) {
		enemy.set_max_health(1);
		enemy.set_health(1);
		enemy.set_damage(0);
		return enemy;
	}
	behavior->second->configure(enemy, rng_);
	return enemy;
}

const IEnemyBehavior *EnemySpawnService::select_group(
	const std::vector<const IEnemyBehavior *> &options)
{
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const IEnemyBehavior *behavior : options) {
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

void EnemySpawnService::sort_by_distance(
	std::vector<math::Coordinate> &candidates)
{
	const auto initial_position = candidates.front();
	std::ranges::sort(candidates, [&initial_position](const auto &left,
							  const auto &right) {
		return left.distance_to(initial_position) <
		       right.distance_to(initial_position);
	});
}

void EnemySpawnService::spawn_group(
	const domain::world::Map &map, const IEnemyBehavior &behavior,
	const std::vector<math::Coordinate> &candidates)
{
	const auto members = behavior.group_members(rng_);
	if (members.empty() || candidates.empty()) {
		return;
	}
	if (members.size() > candidates.size() &&
	    behavior.requires_full_group()) {
		return;
	}

	const std::size_t count = std::min(members.size(), candidates.size());
	std::vector<domain::enemy::Enemy> group;
	group.reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		group.push_back(make_enemy(members[i],
					   { map.get_id(), candidates[i] }));
	}

	for (domain::enemy::Enemy &enemy : group) {
		enemy.set_group_id(++next_group_id_);
	}
	behavior.link_group(group);
	for (domain::enemy::Enemy &enemy : group) {
		enemies_.insert_or_assign(enemy.get_id(), std::move(enemy));
	}
}

void EnemySpawnService::spawn_in_map(const domain::world::Map &map)
{
	if (map.get_type() != domain::world::MapType::Cavern) {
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
		auto candidates = available_tiles(map);
		if (candidates.empty()) {
			return;
		}
		sort_by_distance(candidates);
		spawn_group(map, *behavior, candidates);
	}
}

std::vector<math::Coordinate>
EnemySpawnService::available_tiles(const domain::world::Map &map) const
{
	std::vector<math::Coordinate> result;
	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			const math::Coordinate coordinate{ x, y };
			const domain::world::Tile *tile =
				map.tile_at(coordinate);
			if (tile != nullptr && tile->properties.spawn_zone &&
			    map.is_walkable(coordinate) &&
			    !is_occupied(coordinate, map)) {
				result.push_back(coordinate);
			}
		}
	}
	return result;
}

bool EnemySpawnService::is_occupied(const math::Coordinate &coordinate,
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
		if (entry.second.get_position().map_id == map.get_id() &&
		    entry.second.get_position().coordinate == coordinate) {
			return true;
		}
	}
	return false;
}
} // namespace application::enemy
