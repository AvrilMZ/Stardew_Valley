//
// Implementaciones concretas de cada clase de enemigo.
//

#ifndef STARDEW_VALLEY_ENEMY_BEHAVIORS_H
#define STARDEW_VALLEY_ENEMY_BEHAVIORS_H

#include <cstdint>
#include <random>
#include <string_view>
#include <vector>

#include "server/domain/enemy/combat.h"
#include "server/domain/enemy/enemy.h"

namespace application::enemy
{
/**
 * @brief Política de aparición, configuración y muerte de un enemigo.
 */
class IEnemyBehavior {
    public:
	virtual ~IEnemyBehavior() = default;

	/**
	 * @brief Obtiene el tipo de enemigo.
	 */
	[[nodiscard]] virtual EnemyKind kind() const noexcept = 0;

	/**
	 * @brief Identificador de configuración de esta clase de enemigo.
	 *
	 * Es la clave usada en `GameConfig` y la que se reporta al progreso de
	 * la comunidad al registrar una muerte.
	 */
	[[nodiscard]] virtual std::string_view config_id() const noexcept = 0;

	/**
	 * @brief Indica si este comportamiento puede iniciar un grupo.
	 *
	 * Los acompañantes, como el vampiro macho, no lideran grupos.
	 */
	[[nodiscard]] virtual bool is_group_leader() const noexcept
	{
		return true;
	}

	/**
	 * @brief Indica si sólo puede existir un enemigo de este tipo por mapa.
	 */
	[[nodiscard]] virtual bool unique_per_map() const noexcept
	{
		return false;
	}

	/**
	 * @brief Indica si el enemigo revive con la sangre de un jugador herido.
	 */
	[[nodiscard]] virtual bool revived_by_blood() const noexcept
	{
		return false;
	}

	/**
	 * @brief Indica si el enemigo puede ser derrotado.
	 */
	[[nodiscard]] virtual bool can_be_killed() const noexcept
	{
		return true;
	}

	/**
	 * @brief Indica si el grupo no puede aparecer incompleto.
	 */
	[[nodiscard]] virtual bool requires_full_group() const noexcept
	{
		return false;
	}

	/**
	 * @brief Indica si el enemigo puede aparecer en el nivel indicado.
	 *
	 * @param cavern_level Nivel de la caverna donde se intenta aparecer.
	 * @param unique_present Si ya hay un ejemplar único en el mapa.
	 * @return true si cumple los requisitos de aparición.
	 */
	[[nodiscard]] virtual bool
	can_spawn(int cavern_level, bool unique_present) const noexcept = 0;

	/**
	 * @brief Obtiene el peso relativo de aparición de este tipo.
	 */
	[[nodiscard]] virtual std::int32_t spawn_weight() const noexcept = 0;

	/**
	 * @brief Obtiene los tipos que forman un grupo de este enemigo.
	 *
	 * @param rng Generador aleatorio para decidir la composición.
	 * @return Tipos de enemigo que aparecerán juntos.
	 */
	[[nodiscard]] virtual std::vector<EnemyKind>
	group_members(std::mt19937 &rng) const = 0;

	/**
	 * @brief Calcula las estadísticas con las que nace un enemigo.
	 *
	 * @param rng Generador aleatorio para las estadísticas variables.
	 * @return Estadísticas iniciales del enemigo.
	 */
	[[nodiscard]] virtual domain::enemy::EnemyStats
	initial_stats(std::mt19937 &rng) const = 0;

	/**
	 * @brief Vincula a los integrantes de un grupo, si corresponde.
	 *
	 * @param group Enemigos del grupo que se deben vincular entre sí.
	 */
	virtual void link_group(std::vector<domain::enemy::Enemy> &group) const
	{
		(void)group;
	}

	/**
	 * @brief Resuelve los efectos de la muerte de este enemigo.
	 *
	 * @param rng Generador aleatorio para el botín o la reaparición.
	 * @return Recompensa, sangre o frenesí producidos por la muerte.
	 */
	[[nodiscard]] virtual domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const = 0;

	/**
	 * @brief Aplica el frenesí a este enemigo cuando muere su pareja.
	 *
	 * @param enemy Enemigo que debe entrar en frenesí.
	 */
	virtual void apply_frenzy(domain::enemy::Enemy &enemy) const noexcept
	{
		(void)enemy;
	}
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_BEHAVIORS_H
