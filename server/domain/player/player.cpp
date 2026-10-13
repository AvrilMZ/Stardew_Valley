//
// Created by avril on 12/10/26.
//
#include "player.h"

namespace domain::player
{
Player::Player(const core::PlayerId id, const std::string_view name)
	: id_(id)
	, name_(name)
	, health_(0) // CHECK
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

math::Coordinate Player::get_position() const noexcept
{
	return pos_;
}

int Player::get_health() const noexcept
{
	return health_;
}

void Player::set_position(const math::Coordinate p)
{
	pos_ = p;
}
} // namespace domain