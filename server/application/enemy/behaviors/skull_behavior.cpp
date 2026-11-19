//
// Created by avrilmz on 11/16/26.
//

#include "skull_behavior.h"

namespace application::enemy
{
SkullBehavior::SkullBehavior(domain::config::GameConfig::SkullStats stats)
	: StatsEnemyBehavior(domain::config::GameConfig::EnemyStats{})
	, stats_(stats)
{
}

domain::enemy::EnemyKind SkullBehavior::kind() const noexcept
{
	return domain::enemy::EnemyKind::Skull;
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

std::vector<domain::enemy::EnemyKind>
SkullBehavior::group_members(std::mt19937 &rng) const
{
	(void)rng;
	return { kind() };
}

void SkullBehavior::configure(domain::enemy::Enemy &enemy,
			      std::mt19937 &rng) const
{
	const bool green = (rng() % 2U) == 0U;

	enemy.set_max_health(stats_.health);
	enemy.set_health(stats_.health);
	if (green) {
		enemy.set_flame(domain::enemy::FlameType::Green);
		enemy.set_damage(stats_.damage_flame_green);
		enemy.set_speed_multiplier(stats_.speed_flame_green);
		return;
	}

	enemy.set_flame(domain::enemy::FlameType::Blue);
	enemy.set_damage(stats_.damage_flame_blue);
	enemy.set_speed_multiplier(stats_.speed_flame_blue);
}

domain::enemy::DeathResolution SkullBehavior::death_effect(std::mt19937 &) const
{
	return {};
}
} // namespace application::enemy
