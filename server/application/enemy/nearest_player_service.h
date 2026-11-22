#ifndef STARDEW_VALLEY_NEAREST_PLAYER_SERVICE_H
#define STARDEW_VALLEY_NEAREST_PLAYER_SERVICE_H

#include "server/application/player/player_manager.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map_position.h"

namespace application::enemy
{
class NearestPlayerService final {
    public:
	explicit NearestPlayerService(player::PlayerManager &players) noexcept;

	/**
	 * @brief Busca al jugador activo más cercano dentro del radio indicado.
	 *
	 * @param position Posición desde la que se calcula la distancia.
	 * @param radius Distancia máxima aceptada.
	 * @return Jugador más cercano del mismo mapa o nullptr si no hay ninguno.
	 */
	[[nodiscard]] domain::player::Player *
	find_nearest(const domain::world::MapPosition &position,
		     double radius) const;

    private:
	player::PlayerManager &players_;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_NEAREST_PLAYER_SERVICE_H
