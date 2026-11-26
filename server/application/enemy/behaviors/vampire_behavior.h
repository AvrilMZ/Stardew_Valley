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
#include <string>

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
	VampireBehavior(EnemyKind kind,
			domain::config::GameConfig::EnemyStats stats,
			EnemyKind partner_kind,
			const domain::config::GameConfig::Frenzy &frenzy,
			bool leader, VampireSpawnConfig spawn,
			std::string config_id);

	[[nodiscard]] EnemyKind kind() const noexcept override;

	/**
	 * @brief Indica si este integrante lidera el grupo.
	 */
	[[nodiscard]] bool is_group_leader() const noexcept override;

	/**
	 * @brief Indica que la pareja debe aparecer completa.
	 */
	[[nodiscard]] bool requires_full_group() const noexcept override;

	/**
	 * @brief Indica que el vampiro revive con sangre cercana.
	 */
	[[nodiscard]] bool revived_by_blood() const noexcept override;

	/**
	 * @brief Permite aparecer sólo si la pareja está habilitada.
	 *
	 * @param cavern_level Nivel de la caverna.
	 * @param unique_present Sin uso en esta especie.
	 * @return true si la pareja puede aparecer en ese nivel.
	 */
	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	/**
	 * @brief Obtiene el peso de aparición de la pareja.
	 */
	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	/**
	 * @brief Devuelve los dos tipos que forman la pareja.
	 *
	 * @param rng Generador sin uso en esta especie.
	 * @return Tipos de ambos vampiros.
	 */
	[[nodiscard]] std::vector<EnemyKind>
	group_members(std::mt19937 &rng) const override;

	/**
	 * @brief Vincula a los dos vampiros como pareja.
	 *
	 * @param group Grupo con los dos integrantes ya creados.
	 */
	void
	link_group(std::vector<domain::enemy::Enemy> &group) const override;

	/**
	 * @brief Pide sangre y frenesí para la pareja al morir.
	 *
	 * @param rng Generador aleatorio para el botín.
	 * @return Recompensa, sangre y frenesí producidos.
	 */
	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

	/**
	 * @brief Aplica a la pareja el multiplicador de frenesí correspondiente.
	 *
	 * @param enemy Vampiro que debe entrar en frenesí.
	 */
	void apply_frenzy(domain::enemy::Enemy &enemy) const noexcept override;

    private:
	EnemyKind kind_;
	EnemyKind partner_kind_;
	domain::config::GameConfig::Frenzy frenzy_;
	bool leader_;
	VampireSpawnConfig spawn_;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_VAMPIRE_BEHAVIOR_H
