//
// Created by avril on 19/10/26.
//

#include "bed.h"

namespace domain::decoration
{
Bed::Bed(const core::PlaceableId &id, const core::ItemId &type,
	 const world::MapPosition &position,
	 const math::Coordinate &spawn_position, const core::PlayerId &owner)
	: Placeable(id, type, position)
	, spawn_position_(spawn_position)
	, owner_(owner)
{
}

core::PlayerId Bed::get_owner() const noexcept
{
	return owner_;
}

math::Coordinate Bed::get_spawn_position() const noexcept
{
	return spawn_position_;
}

void Bed::sleep(player::Player &player)
{
	if (player.get_id() != owner_) {
		return;
	}

	player.sleep();
	player.set_position(
		world::MapPosition{ get_position().map_id, spawn_position_ });
}

} // namespace domain::decoration
