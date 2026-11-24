//
// Comportamiento de cada clase de enemigo.
//

#ifndef STARDEW_VALLEY_ENEMY_BEHAVIOR_H
#define STARDEW_VALLEY_ENEMY_BEHAVIOR_H

#include "i_enemy_behavior.h"

#include <cstdint>
#include <random>
#include <string>
#include <string_view>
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
	StatsEnemyBehavior(const domain::config::GameConfig::EnemyStats &stats,
			   std::string config_id);

	[[nodiscard]] std::string_view config_id() const noexcept override;

	/**
	 * @brief Obtiene el peso de aparición configurado.
	 */
	[[nodiscard]] std::int32_t spawn_weight() const noexcept override;

	/**
	 * @brief Indica si el nivel y la unicidad permiten aparecer.
	 *
	 * @param cavern_level Nivel de la caverna.
	 * @param unique_present Si ya existe un ejemplar único en el mapa.
	 * @return true si puede aparecer.
	 */
	[[nodiscard]] bool
	can_spawn(int cavern_level,
		  bool unique_present) const noexcept override;

	/**
	 * @brief Traslada la configuración a estadísticas de dominio.
	 *
	 * @param rng Generador aleatorio sin uso en esta implementación.
	 * @return Vida, daño y velocidad iniciales.
	 */
	[[nodiscard]] domain::enemy::EnemyStats
	initial_stats(std::mt19937 &rng) const override;

	/**
	 * @brief Calcula el oro soltado al morir según la probabilidad configurada.
	 *
	 * @param rng Generador aleatorio de la tirada.
	 * @return Oro obtenido, cero si no cae nada.
	 */
	[[nodiscard]] domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const override;

    protected:
	/**
	 * @brief Obtiene las estadísticas configuradas de la especie.
	 */
	[[nodiscard]] const domain::config::GameConfig::EnemyStats &
	stats() const noexcept;

	/**
	 * @brief Tira el oro de recompensa.
	 *
	 * @param rng Generador aleatorio de la tirada.
	 * @return Oro ganado o cero.
	 */
	[[nodiscard]] std::int32_t roll_gold(std::mt19937 &rng) const;

    private:
	domain::config::GameConfig::EnemyStats stats_;
	std::string config_id_;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_BEHAVIOR_H
