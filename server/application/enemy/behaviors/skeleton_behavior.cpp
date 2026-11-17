//
// Created by avrilmz on 11/16/26.
//

#include "skeleton_behavior.h"

namespace application::enemy
{
domain::enemy::EnemyKind SkeletonBehavior::kind() const noexcept
{
	return domain::enemy::EnemyKind::Skeleton;
}

std::vector<domain::enemy::EnemyKind>
SkeletonBehavior::group_members(std::mt19937 &rng) const
{
	(void)rng;
	return { kind() };
}

domain::enemy::DeathResolution
SkeletonBehavior::death_effect(std::mt19937 &rng) const
{
	domain::enemy::DeathResolution outcome =
		StatsEnemyBehavior::death_effect(rng);
	outcome.revive_seconds = stats().revive_seconds;
	return outcome;
}
} // namespace application::enemy
