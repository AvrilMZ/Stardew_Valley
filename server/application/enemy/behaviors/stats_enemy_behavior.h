//
// Comportamiento de cada clase de enemigo.
//

#ifndef STARDEW_VALLEY_ENEMY_BEHAVIOR_H
#define STARDEW_VALLEY_ENEMY_BEHAVIOR_H

#include "i_enemy_behavior.h"

#include <cstdint>
#include <random>
#include <vector>

#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"

namespace application::enemy
{
/**
 * @brief Comportamiento común para enemigos configurados con `EnemyStats`.
 */
class StatsEnemyBehavior : public IEnemyBehavior {
    public:
	explicit StatsEnemyBehavior(
		domain::config::GameConfig::EnemyStats stats);

	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	void configure(domain::enemy::Enemy &enemy,
		       std::mt19937 &rng) const override;

	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

    protected:
	[[nodiscard]] const domain::config::GameConfig::EnemyStats &
	stats() const noexcept;

	[[nodiscard]] std::int32_t roll_gold(std::mt19937 &rng) const;

    private:
	domain::config::GameConfig::EnemyStats stats_;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_BEHAVIOR_H
