//
// Created by avrilmz on 11/16/26.
//

#include "stats_enemy_behavior.h"

#include <utility>

namespace application::enemy
{
StatsEnemyBehavior::StatsEnemyBehavior(
	const domain::config::GameConfig::EnemyStats &stats,
	std::string config_id)
	: stats_(stats)
	, config_id_(std::move(config_id))
{
}

std::string_view StatsEnemyBehavior::config_id() const noexcept
{
	return config_id_;
}

std::int32_t StatsEnemyBehavior::spawn_weight() const noexcept
{
	return stats_.spawn_weight;
}

bool StatsEnemyBehavior::can_spawn(const int cavern_level,
				   const bool unique_present) const noexcept
{
	if (stats_.spawn_weight <= 0 ||
	    stats_.min_cavern_level > cavern_level) {
		return false;
	}

	return !unique_per_map() || !unique_present;
}

domain::enemy::EnemyStats
StatsEnemyBehavior::initial_stats(std::mt19937 &rng) const
{
	(void)rng;
	return domain::enemy::EnemyStats{ .health = stats_.health,
					  .damage = stats_.damage,
					  .speed_multiplier =
						  stats_.speed_multiplier };
}

domain::enemy::DeathResolution
StatsEnemyBehavior::death_effect(std::mt19937 &rng) const
{
	domain::enemy::DeathResolution outcome;
	outcome.gold_reward = roll_gold(rng);
	return outcome;
}

const domain::config::GameConfig::EnemyStats &
StatsEnemyBehavior::stats() const noexcept
{
	return stats_;
}

std::int32_t StatsEnemyBehavior::roll_gold(std::mt19937 &rng) const
{
	if (stats_.gold_reward <= 0 || stats_.drop_chance <= 0.0) {
		return 0;
	}

	std::uniform_real_distribution<double> probability(0.0, 1.0);
	return probability(rng) < stats_.drop_chance ? stats_.gold_reward : 0;
}
} // namespace application::enemy