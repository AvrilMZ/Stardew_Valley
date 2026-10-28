//
// Created by avril on 19/10/26.
//

#include "placeable.h"

#include <utility>

namespace domain::decoration
{
Placeable::Placeable(core::PlaceableId id, core::ItemId type,
		     world::MapPosition position)
	: id_(id)
	, type_(std::move(type))
	, position_(position)
{
}

core::PlaceableId Placeable::get_id() const noexcept
{
	return id_;
}

core::ItemId Placeable::get_type() const noexcept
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
