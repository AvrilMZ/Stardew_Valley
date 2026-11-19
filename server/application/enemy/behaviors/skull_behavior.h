//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_SKULL_BEHAVIOR_H
#define STARDEW_VALLEY_SKULL_BEHAVIOR_H
#include "stats_enemy_behavior.h"

namespace application::enemy
{
/**
 * @brief Calavera: única por mapa, invulnerable y con llama aleatoria.
 */
class SkullBehavior : public StatsEnemyBehavior {
    public:
	explicit SkullBehavior(domain::config::GameConfig::SkullStats stats);

	[[nodiscard]] domain::enemy::EnemyKind kind() const noexcept override;

	[[nodiscard]] bool unique_per_map() const noexcept override;

	[[nodiscard]] bool can_be_killed() const noexcept override;

	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	[[nodiscard]] std::vector<domain::enemy::EnemyKind>
	group_members(std::mt19937 &rng) const override;

	void configure(domain::enemy::Enemy &enemy,
		       std::mt19937 &rng) const override;

	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

    private:
	domain::config::GameConfig::SkullStats stats_;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_SKULL_BEHAVIOR_H
