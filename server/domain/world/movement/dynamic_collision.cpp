#include "dynamic_collision.h"

#include <utility>

namespace domain::world
{
void DynamicCollision::set_entities(
	std::vector<const MovableEntity *> entities) noexcept
{
	entities_ = std::move(entities);
}

bool DynamicCollision::is_occupied(const MovableEntity &self,
				   const MapPosition &position) const noexcept
{
	for (const MovableEntity *entity : entities_) {
		if (entity != nullptr && entity != &self &&
		    entity->get_position() == position) {
			return true;
		}
	}
	return false;
}
} // namespace domain::world
