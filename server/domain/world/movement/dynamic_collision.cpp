#include "dynamic_collision.h"

#include <utility>

#include "../map/tile_units.h"

namespace domain::world
{
void DynamicCollision::set_entities(
	std::vector<const MovableEntity *> entities) noexcept
{
	entities_ = std::move(entities);
}

bool DynamicCollision::is_occupied(const MovableEntity &self,
				   const core::MapId map_id,
				   const math::Coordinate &units) const noexcept
{
	const MapPosition destination{
		.map_id = map_id, .coordinate = TileUnits::containing(units)
	};

	for (const MovableEntity *entity : entities_) {
		if (entity == nullptr || entity == &self ||
		    entity->get_position().map_id != map_id) {
			continue;
		}

		// Tile que ocupa cada entidad (colisión puntual).
		if (entity->get_position() == destination) {
			return true;
		}

		// Evito que un sprite pase por encima de otro cuando ambos están
		// a distinto lado de la mitad de un tile.
		if (TileUnits::overlaps(entity->get_units(), units)) {
			return true;
		}
	}
	return false;
}
} // namespace domain::world
