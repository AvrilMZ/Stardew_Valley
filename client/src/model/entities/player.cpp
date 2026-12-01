#include "player.h"

Player::Player(int start_x, int start_y)
	: x(start_x)
	, y(start_y)
	, dir(common::Direction::DOWN)
	, moving(false)
	, action(ToolAction::NONE)
	, action_seq(0)
	, hurt_seq(0)
{
}

void Player::update(int new_x, int new_y, common::Direction new_dir,
		    bool walking)
{
	x = new_x;
	y = new_y;
	dir = new_dir;
	moving = walking;
}

void Player::start_tool_use(ToolAction new_action)
{
	action = new_action;
	++action_seq;
}

void Player::take_hit()
{
	++hurt_seq;
}

int Player::get_x() const
{
	return x;
}

int Player::get_y() const
{
	return y;
}

common::Direction Player::get_direction() const
{
	return dir;
}

bool Player::is_moving() const
{
	return moving;
}

ToolAction Player::get_action() const
{
	return action;
}

uint8_t Player::get_action_seq() const
{
	return action_seq;
}

uint8_t Player::get_hurt_seq() const
{
	return hurt_seq;
}
