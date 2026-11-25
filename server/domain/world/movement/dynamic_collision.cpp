#include "dynamic_collision.h"

#include <cstdlib>
#include <utility>

#include "common/config.h"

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
		.map_id = map_id, .coordinate = MovableEntity::tile_of(units)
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
		const math::Coordinate other = entity->get_units();
		if (std::abs(other.x - units.x) < UNITS_PER_TILE &&
		    std::abs(other.y - units.y) < UNITS_PER_TILE) {
			return true;
		}
	}
	return false;
}
} // namespace domain::world
