#ifndef STARDEW_VALLEY_DYNAMIC_COLLISION_H
#define STARDEW_VALLEY_DYNAMIC_COLLISION_H

#include <vector>

#include "server/domain/world/movement/movable_entity.h"

namespace domain::world
{
/**
 * @brief Colisiones entre las entidades móviles del mundo.
 *
 * Se guardan punteros para leer siempre la posición vigente durante un tick.
 */
class DynamicCollision final {
    public:
	/**
	 * @brief Reemplaza las entidades que participan de las colisiones.
	 */
	void set_entities(std::vector<const MovableEntity *> entities) noexcept;

	/**
	 * @brief Indica si otra entidad ocupa la posición exacta indicada.
	 *
	 * @param self Entidad que se quiere mover (no se cuenta a sí misma).
	 * @param map_id Mapa de destino.
	 * @param units Posición exacta destino, en unidades del mundo.
	 */
	[[nodiscard]] bool
	is_occupied(const MovableEntity &self, core::MapId map_id,
		    const math::Coordinate &units) const noexcept;

    private:
	std::vector<const MovableEntity *> entities_;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_DYNAMIC_COLLISION_H
