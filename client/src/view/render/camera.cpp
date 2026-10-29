#include "camera.h"

#include <algorithm>

static int clamp_to_map(int position, int map_size, int screen_size)
{
	if (map_size <= screen_size)
		return map_size == 0 ? position : 0;
	return std::clamp(position, 0, map_size - screen_size);
}

Camera::Camera(int screen_width, int screen_height)
	: width(screen_width)
	, height(screen_height)
{
}

void Camera::set_screen_size(int screen_width, int screen_height)
{
	width = screen_width;
	height = screen_height;
}

void Camera::set_map_size(int map_w, int map_h)
{
	map_width = map_w;
	map_height = map_h;
}

void Camera::follow(int target_x, int target_y)
{
	x = clamp_to_map(target_x - width / 2, map_width, width);
	y = clamp_to_map(target_y - height / 2, map_height, height);
}

SDL2pp::Rect Camera::to_screen(const SDL2pp::Rect &world) const
{
	return SDL2pp::Rect(world.x - x, world.y - y, world.w, world.h);
}

bool Camera::is_visible(const SDL2pp::Rect &world) const
{
	return world.x + world.w > x && world.x < x + width &&
	       world.y + world.h > y && world.y < y + height;
}
