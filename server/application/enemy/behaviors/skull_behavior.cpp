//
// Created by avrilmz on 11/16/26.
//

#include "skull_behavior.h"

#include <utility>

namespace application::enemy
{
SkullBehavior::SkullBehavior(const domain::config::GameConfig::SkullStats stats,
			     std::string config_id)
	: StatsEnemyBehavior(domain::config::GameConfig::EnemyStats{},
			     std::move(config_id))
	, stats_(stats)
{
}

EnemyKind SkullBehavior::kind() const noexcept
{
	return EnemyKind::Skull;
}

bool SkullBehavior::unique_per_map() const noexcept
{
	return true;
}

bool SkullBehavior::can_be_killed() const noexcept
{
	return false;
}

bool SkullBehavior::can_spawn(const int cavern_level,
			      const bool unique_present) const noexcept
{
	return stats_.spawn_weight > 0 &&
	       stats_.min_cavern_level <= cavern_level && !unique_present;
}

std::int32_t SkullBehavior::spawn_weight() const noexcept
{
	return stats_.spawn_weight;
}

std::vector<EnemyKind> SkullBehavior::group_members(std::mt19937 &rng) const
{
	(void)rng;
	return { kind() };
}

domain::enemy::EnemyStats SkullBehavior::initial_stats(std::mt19937 &rng) const
{
	const bool green = (rng() % 2U) == 0U;

	return domain::enemy::EnemyStats{
		.health = stats_.health,
		.damage = green ? stats_.damage_flame_green :
				  stats_.damage_flame_blue,
		.speed_multiplier = green ? stats_.speed_flame_green :
					    stats_.speed_flame_blue,
		.flame = green ? FlameType::Green : FlameType::Blue,
	};
}

domain::enemy::DeathResolution SkullBehavior::death_effect(std::mt19937 &) const
{
	return {};
}
} // namespace application::enemy
