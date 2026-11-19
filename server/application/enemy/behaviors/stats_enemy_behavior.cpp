//
// Created by avrilmz on 11/16/26.
//

#include "stats_enemy_behavior.h"

namespace application::enemy
{
StatsEnemyBehavior::StatsEnemyBehavior(
	domain::config::GameConfig::EnemyStats stats)
	: stats_(stats)
{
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

void StatsEnemyBehavior::configure(domain::enemy::Enemy &enemy,
				   std::mt19937 &rng) const
{
	(void)rng;
	enemy.set_max_health(stats_.health);
	enemy.set_health(stats_.health);
	enemy.set_damage(stats_.damage);
	enemy.set_speed_multiplier(stats_.speed_multiplier);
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