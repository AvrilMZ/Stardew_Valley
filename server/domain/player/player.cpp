//
// Created by avril on 12/10/26.
//
#include "player.h"

namespace domain::player
{
Player::Player(const core::PlayerId id, const std::string_view name, world::MapPosition spawn)
	: id_(id)
	, name_(name)
	, pos_(spawn)
	, health_(100)
{
}

core::PlayerId Player::get_id() const noexcept
{
	return id_;
}

std::string_view Player::get_name() const noexcept
{
	return name_;
}

world::MapPosition Player::get_position() const noexcept
{
	return pos_;
}

const MovementState& Player::get_movement() const noexcept
{
	return movement_;
}

int Player::get_health() const noexcept
{
	return health_;
}

void Player::set_position(const world::MapPosition p)
{
	pos_ = p;
}

void Player::set_moving(const bool moving) noexcept
{
	movement_.is_moving = moving;
}

void Player::set_direction(const core::Direction d) noexcept
{
	movement_.direction = d;
}
} // namespace domain