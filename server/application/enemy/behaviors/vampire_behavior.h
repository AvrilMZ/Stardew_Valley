//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_VAMPIRE_BEHAVIOR_H
#define STARDEW_VALLEY_VAMPIRE_BEHAVIOR_H
#include "stats_enemy_behavior.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"

#include <cstdint>
#include <random>

namespace application::enemy
{
/**
 * @brief Configuración de aparición de una pareja de vampiros.
 */
struct VampireSpawnConfig {
	bool spawnable{ false };
	std::int32_t spawn_weight{ 0 };
	std::int32_t min_cavern_level{ 0 };
};

/**
 * @brief Vampiro o vampira: aparece en pareja y revive con sangre.
 *
 * Al morir uno de los dos, el otro entra en frenesí. La vampira acelera y
 * el vampiro aumenta su daño.
 */
class VampireBehavior : public StatsEnemyBehavior {
    public:
	VampireBehavior(domain::enemy::EnemyKind kind,
			domain::config::GameConfig::EnemyStats stats,
			domain::enemy::EnemyKind partner_kind,
			const domain::config::GameConfig::Frenzy &frenzy,
			bool leader, VampireSpawnConfig spawn);

	[[nodiscard]] domain::enemy::EnemyKind kind() const noexcept override;

	[[nodiscard]] bool is_group_leader() const noexcept override;

	[[nodiscard]] bool requires_full_group() const noexcept override;

	[[nodiscard]] bool revived_by_blood() const noexcept override;

	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	[[nodiscard]] std::vector<domain::enemy::EnemyKind>
	group_members(std::mt19937 &rng) const override;

	void
	link_group(std::vector<domain::enemy::Enemy> &group) const override;

	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

	void apply_frenzy(domain::enemy::Enemy &enemy) const noexcept override;

    private:
	domain::enemy::EnemyKind kind_;
	domain::enemy::EnemyKind partner_kind_;
	domain::config::GameConfig::Frenzy frenzy_;
	bool leader_;
	VampireSpawnConfig spawn_;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_VAMPIRE_BEHAVIOR_H
