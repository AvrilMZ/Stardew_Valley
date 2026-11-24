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

	[[nodiscard]] EnemyKind kind() const noexcept override;

	/**
	 * @brief Forma una manada de orcos según la configuración.
	 *
	 * @param rng Generador aleatorio del tamaño de la manada.
	 * @return Tipos de enemigo de la manada.
	 */
	[[nodiscard]] std::vector<EnemyKind>
	group_members(std::mt19937 &rng) const override;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_ORC_BEHAVIOR_H
