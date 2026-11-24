#ifndef STARDEW_VALLEY_DYNAMIC_COLLISION_H
#define STARDEW_VALLEY_DYNAMIC_COLLISION_H

#include <vector>

#include "server/domain/world/movement/movable_entity.h"

namespace domain::world
{
/**
 * @brief Colisiones entre las entidades móviles del mundo.
 *
 * El cliente resuelve la hitbox visual, así que acá alcanza con comparar el
 * tile que ocupa cada entidad (colisión puntual). Se guardan punteros, no
 * copias, para leer siempre la posición vigente mientras las entidades se
 * desplazan durante un mismo tick.
 */
class DynamicCollision final {
    public:
	/**
	 * @brief Reemplaza las entidades que participan de las colisiones.
	 */
	void set_entities(std::vector<const MovableEntity *> entities) noexcept;

	/**
	 * @brief Indica si otra entidad ocupa el tile indicado.
	 *
	 * @param self Entidad que se quiere mover (no se cuenta a sí misma).
	 * @param position Mapa y tile destino.
	 */
	[[nodiscard]] bool
	is_occupied(const MovableEntity &self,
		    const MapPosition &position) const noexcept;

    private:
	std::vector<const MovableEntity *> entities_;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_DYNAMIC_COLLISION_H
