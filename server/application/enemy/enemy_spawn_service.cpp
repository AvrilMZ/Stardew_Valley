#include "enemy_spawn_service.h"

#include <algorithm>

#include "server/domain/world/map/tile_units.h"
#include "server/domain/world/map/position_search.h"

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
		if (!behavior->is_group_leader() ||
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
	const domain::enemy::EnemyStats stats =
		behavior_by_kind_.at(kind)->initial_stats(rng_);

	return domain::enemy::Enemy{ ++next_id_, kind, position, stats };
}

const IEnemyBehavior *EnemySpawnService::select_group(
	const std::vector<const IEnemyBehavior *> &options)
{
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const IEnemyBehavior *behavior : options) {
		weights.push_back(behavior->spawn_weight());
	}

	std::discrete_distribution<std::size_t> distribution(weights.begin(),
							     weights.end());
	return options[distribution(rng_)];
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

		std::vector<math::Coordinate> candidates;
		for (const math::Coordinate &candidate :
		     domain::world::PositionSearch::find_free_tiles(map)) {
			const domain::world::Tile *tile =
				map.tile_at(candidate);
			if (tile == nullptr || !tile->properties.spawn_zone ||
			    is_occupied(candidate, map)) {
				continue;
			}
			candidates.push_back(candidate);
		}
		if (candidates.empty()) {
			return;
		}
		
		spawn_group(map, *behavior, candidates);
	}
}

bool EnemySpawnService::is_occupied(const math::Coordinate &coordinate,
				    const domain::world::Map &map) const
{
	for (const domain::player::Player *player : players_.all()) {
		if (player != nullptr &&
		    player->get_position().map_id == map.get_id() &&
		    domain::world::TileUnits::covers(player->get_units(),
						     coordinate)) {
			return true;
		}
	}
	for (const auto &entry : enemies_) {
		if (entry.second.get_position().map_id == map.get_id() &&
		    domain::world::TileUnits::covers(entry.second.get_units(),
						     coordinate)) {
			return true;
		}
	}
	return false;
}
} // namespace application::enemy
