//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_SKELETON_BEHAVIOR_H
#define STARDEW_VALLEY_SKELETON_BEHAVIOR_H
#include "stats_enemy_behavior.h"

namespace application::enemy
{
/**
 * @brief Esqueleto: revive por tiempo después de morir.
 */
class SkeletonBehavior : public StatsEnemyBehavior {
    public:
	using StatsEnemyBehavior::StatsEnemyBehavior;

	[[nodiscard]] domain::enemy::EnemyKind kind() const noexcept override;

	[[nodiscard]] std::vector<domain::enemy::EnemyKind>
	group_members(std::mt19937 &rng) const override;

	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_SKELETON_BEHAVIOR_H
