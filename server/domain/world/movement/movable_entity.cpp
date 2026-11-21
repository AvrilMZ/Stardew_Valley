//
// Created by avrilmz on 11/19/26.
//

#include "movable_entity.h"

#include "common/config.h"

namespace domain::world
{
MovableEntity::MovableEntity(MapPosition position) noexcept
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
	// El tile es el que la entidad ocupa en su mayor parte, aunque esté
	// detenida entre dos tiles.
	position_.coordinate = math::Coordinate{
		(units_.x + UNITS_PER_TILE / 2) / UNITS_PER_TILE,
		(units_.y + UNITS_PER_TILE / 2) / UNITS_PER_TILE
	};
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
