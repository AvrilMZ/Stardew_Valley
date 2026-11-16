//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_ORC_BEHAVIOR_H
#define STARDEW_VALLEY_ORC_BEHAVIOR_H
#include "stats_enemy_behavior.h"
#include "server/domain/enemy/enemy.h"

#include <random>

namespace application::enemy
{
/**
 * @brief Orco: aparece en manadas y puede soltar oro.
 */
class OrcBehavior : public StatsEnemyBehavior {
    public:
	using StatsEnemyBehavior::StatsEnemyBehavior;

	[[nodiscard]] domain::enemy::EnemyKind kind() const noexcept override;

	[[nodiscard]] std::vector<domain::enemy::EnemyKind>
	group_members(std::mt19937 &rng) const override;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_ORC_BEHAVIOR_H
