#include "skeleton_behavior.h"

namespace application::enemy
{
using domain::enemy::DeathResolution;

EnemyKind SkeletonBehavior::kind() const noexcept
{
	return EnemyKind::Skeleton;
}

std::vector<EnemyKind> SkeletonBehavior::group_members(std::mt19937 &rng) const
{
	(void)rng;
	return { kind() };
}

DeathResolution SkeletonBehavior::death_effect(std::mt19937 &rng) const
{
	DeathResolution outcome = StatsEnemyBehavior::death_effect(rng);
	outcome.revive_seconds = stats().revive_seconds;
	return outcome;
}
} // namespace application::enemy
