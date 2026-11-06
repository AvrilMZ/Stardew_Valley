#include "player.h"

Player::Player(int start_x, int start_y)
	: x(start_x)
	, y(start_y)
	, dir(DOWN)
	, moving(false)
{
}

void Player::update(int new_x, int new_y, Direction new_dir, bool walking)
{
	x = new_x;
	y = new_y;
	dir = new_dir;
	moving = walking;
}

int Player::get_x() const
{
	return x;
}

int Player::get_y() const
{
	return y;
}

Direction Player::get_direction() const
{
	return dir;
}

bool Player::is_moving() const
{
	return moving;
}
