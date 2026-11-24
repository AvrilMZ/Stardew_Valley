//
// Eventos de combate observables por otras funcionalidades.
//

#ifndef STARDEW_VALLEY_COMBAT_EVENTS_H
#define STARDEW_VALLEY_COMBAT_EVENTS_H

#include "server/domain/community/community_center.h"

namespace application::enemy
{
/**
 * @brief Observador de las muertes de enemigos.
 */
class ICombatEventListener {
    public:
	ICombatEventListener() = default;
	virtual ~ICombatEventListener() = default;

	/**
	 * @brief Avisa de que un enemigo fue derrotado.
	 *
	 * @param event Datos del enemigo, el jugador y el grupo implicados.
	 */
	virtual void on_enemy_killed(const domain::community::EnemyDefeat &event) = 0;

	ICombatEventListener(const ICombatEventListener &) = delete;
	ICombatEventListener &operator=(const ICombatEventListener &) = delete;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_COMBAT_EVENTS_H
