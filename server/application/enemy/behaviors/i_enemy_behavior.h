//
// Implementaciones concretas de cada clase de enemigo.
//

#ifndef STARDEW_VALLEY_ENEMY_BEHAVIORS_H
#define STARDEW_VALLEY_ENEMY_BEHAVIORS_H

#include <cstdint>
#include <random>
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

	[[nodiscard]] virtual domain::enemy::EnemyKind
	kind() const noexcept = 0;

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

	[[nodiscard]] virtual bool
	can_spawn(int cavern_level, bool unique_present) const noexcept = 0;

	[[nodiscard]] virtual std::int32_t spawn_weight() const noexcept = 0;

	/**
	 * @brief Obtiene los tipos que forman un grupo de este enemigo.
	 */
	[[nodiscard]] virtual std::vector<domain::enemy::EnemyKind>
	group_members(std::mt19937 &rng) const = 0;

	/**
	 * @brief Inicializa las estadísticas iniciales de un enemigo.
	 */
	virtual void configure(domain::enemy::Enemy &enemy,
			       std::mt19937 &rng) const = 0;

	/**
	 * @brief Vincula a los integrantes de un grupo, si corresponde.
	 */
	virtual void link_group(std::vector<domain::enemy::Enemy> &group) const
	{
		(void)group;
	}

	[[nodiscard]] virtual domain::enemy::DeathResolution
	death_effect(std::mt19937 &rng) const = 0;

	/**
	 * @brief Aplica el frenesí a este enemigo cuando muere su pareja.
	 */
	virtual void apply_frenzy(domain::enemy::Enemy &enemy) const noexcept
	{
		(void)enemy;
	}
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_BEHAVIORS_H
