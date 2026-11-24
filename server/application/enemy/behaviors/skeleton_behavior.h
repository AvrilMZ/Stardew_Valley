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

	[[nodiscard]] EnemyKind kind() const noexcept override;

	/**
	 * @brief Devuelve un grupo formado por un solo esqueleto.
	 *
	 * @param rng Generador sin uso en esta especie.
	 * @return Lista con el tipo esqueleto.
	 */
	[[nodiscard]] std::vector<EnemyKind>
	group_members(std::mt19937 &rng) const override;

	/**
	 * @brief Programa la reaparición del esqueleto tras su muerte.
	 *
	 * @param rng Generador sin uso en esta especie.
	 * @return Segundos de revive y recompensa de oro.
	 */
	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_SKELETON_BEHAVIOR_H
