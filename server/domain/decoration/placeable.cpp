//
// Created by avril on 19/10/26.
//

#include "placeable.h"

namespace domain::decoration
{
Placeable::Placeable(core::PlaceableId id, PlaceableTypeId type, world::MapPosition position)
	: id_(id), type_(type), position_(position)
{
}

core::PlaceableId Placeable::get_id() const noexcept
{
	return id_;
}

PlaceableTypeId Placeable::get_type() const noexcept
{
	return type_;
}

world::MapPosition Placeable::get_position() const noexcept
{
	return position_;
}

void Placeable::set_position(const world::MapPosition position)
{
	position_ = position;
}
} // namespace domain::decoration
