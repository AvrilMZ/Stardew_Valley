//
// Created by avril on 19/10/26.
//

#include "bed.h"

namespace domain::decoration
{
Bed::Bed(const core::PlaceableId &id, const core::ItemId &type,
	 const world::MapPosition &position,
	 const math::Coordinate &spawn_position)
	: Placeable(id, type, position)
	, spawn_position_(spawn_position)
{
}

core::PlayerId Bed::get_owner() const noexcept
{
	return owner_;
}

bool Bed::is_assigned() const noexcept
{
	return assigned_;
}

void Bed::assign_owner(const core::PlayerId owner) noexcept
{
	owner_ = owner;
	assigned_ = true;
}

math::Coordinate Bed::get_spawn_position() const noexcept
{
	return spawn_position_;
}

void Bed::sleep(player::Player &player)
{
	if (!assigned_ || player.get_id() != owner_) {
		return;
	}

	player.sleep();

	// El jugador siempre reaparece en el lugar donde esta la cama
	player.set_position(
		world::MapPosition{ get_position().map_id, spawn_position_ });
}

} // namespace domain::decoration
