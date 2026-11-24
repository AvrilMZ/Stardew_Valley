//
// Reglas compartidas de alcance para acciones sobre tiles cliqueados.
//

#ifndef STARDEW_VALLEY_INTERACTION_TARGET_H
#define STARDEW_VALLEY_INTERACTION_TARGET_H

#include <optional>

#include "server/domain/world/world.h"

namespace domain::world
{
/**
 * @brief Valida los clicks sobre tiles según el alcance del jugador.
 */
class InteractionTargetResolver {
    public:
	InteractionTargetResolver() = delete;

	/**
	 * @brief Resuelve una coordenada cliqueada dentro del radio del jugador.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param world Mundo donde se resuelve el mapa del jugador.
	 * @param clicked Coordenada cliqueada por el cliente.
	 * @param radius Radio máximo de interacción.
	 * @return Posición validada, o std::nullopt si el click no es alcanzable.
	 */
	[[nodiscard]] static std::optional<MapPosition>
	resolve(const player::Player &player, const World &world,
		const math::Coordinate &clicked, double radius) noexcept;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_INTERACTION_TARGET_H
