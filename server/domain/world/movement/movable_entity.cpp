//
// Created by avrilmz on 11/19/26.
//

#include "movable_entity.h"

#include "common/config.h"
#include "../map/tile_units.h"

namespace domain::world
{
MovableEntity::MovableEntity(const MapPosition position) noexcept
	: position_(position),
	  units_(position.coordinate.x *UNITS_PER_TILE,
		 position.coordinate.y *UNITS_PER_TILE)
{
}

MapPosition MovableEntity::get_position() const noexcept
{
	return position_;
}

void MovableEntity::set_position(const MapPosition position)
{
	position_ = position;
	units_ = math::Coordinate{ position.coordinate.x * UNITS_PER_TILE,
				   position.coordinate.y * UNITS_PER_TILE };
}

math::Coordinate MovableEntity::get_units() const noexcept
{
	return units_;
}

void MovableEntity::set_units(const math::Coordinate units) noexcept
{
	units_ = units;
	position_.coordinate = TileUnits::containing(units);
}

const MovementState &MovableEntity::get_movement() const noexcept
{
	return movement_;
}

core::Direction MovableEntity::get_direction() const noexcept
{
	return movement_.direction;
}

void MovableEntity::set_moving(const bool moving) noexcept
{
	movement_.is_moving = moving;
}

void MovableEntity::set_direction(const core::Direction direction) noexcept
{
	movement_.direction = direction;
}
} // namespace domain::world
