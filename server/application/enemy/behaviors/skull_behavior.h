//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_SKULL_BEHAVIOR_H
#define STARDEW_VALLEY_SKULL_BEHAVIOR_H
#include <string>

#include "stats_enemy_behavior.h"

namespace application::enemy
{
/**
 * @brief Calavera: única por mapa, invulnerable y con llama aleatoria.
 */
class SkullBehavior : public StatsEnemyBehavior {
    public:
	SkullBehavior(domain::config::GameConfig::SkullStats stats,
		      std::string config_id);

	[[nodiscard]] EnemyKind kind() const noexcept override;

	/**
	 * @brief Indica que sólo puede existir una calavera por mapa.
	 */
	[[nodiscard]] bool unique_per_map() const noexcept override;

	/**
	 * @brief Indica que la calavera es invulnerable.
	 */
	[[nodiscard]] bool can_be_killed() const noexcept override;

	/**
	 * @brief Permite aparecer sólo si no hay otra calavera en el mapa.
	 *
	 * @param cavern_level Nivel de la caverna.
	 * @param unique_present Si ya hay una calavera en el mapa.
	 * @return true si puede aparecer.
	 */
	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	/**
	 * @brief Obtiene el peso de aparición de la calavera.
	 */
	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	/**
	 * @brief Devuelve un grupo formado por una sola calavera.
	 *
	 * @param rng Generador sin uso en esta especie.
	 * @return Lista con el tipo calavera.
	 */
	[[nodiscard]] std::vector<EnemyKind>
	group_members(std::mt19937 &rng) const override;

	/**
	 * @brief Elige al azar la llama verde o azul y sus estadísticas.
	 *
	 * @param rng Generador que decide el color de la llama.
	 * @return Estadísticas iniciales de la calavera.
	 */
	[[nodiscard]] domain::enemy::EnemyStats
	initial_stats(std::mt19937 &rng) const override;

	/**
	 * @brief La calavera no produce efectos al ser derrotada.
	 *
	 * @param rng Generador sin uso en esta especie.
	 * @return Resolución vacía.
	 */
	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

    private:
	domain::config::GameConfig::SkullStats stats_;
};
} // namespace application::enemy

#endif //STARDEW_VALLEY_SKULL_BEHAVIOR_H
