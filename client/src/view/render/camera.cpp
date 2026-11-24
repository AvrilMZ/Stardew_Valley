#include "camera.h"

#include <algorithm>

// Keeps one axis of the view inside the map.
int Camera::clamp_axis(int position, int map_size, int screen_size) const
{
	if (map_size <= screen_size)
		return 0;
	return std::clamp(position, 0, map_size - screen_size);
}

Camera::Camera(int screen_width, int screen_height, int search_margin_px)
	: view(0, 0, screen_width, screen_height)
	, search_margin(search_margin_px)
	, map_width(0)
	, map_height(0)
{
}

void Camera::set_screen_size(int screen_width, int screen_height)
{
	view.w = screen_width;
	view.h = screen_height;
	clamp_to_map();
}

void Camera::set_map_size(int map_w, int map_h)
{
	map_width = map_w;
	map_height = map_h;
	clamp_to_map();
}

void Camera::follow(int target_x, int target_y)
{
	view.x = target_x - view.w / 2;
	view.y = target_y - view.h / 2;
	clamp_to_map();
}

void Camera::clamp_to_map()
{
	view.x = clamp_axis(view.x, map_width, view.w);
	view.y = clamp_axis(view.y, map_height, view.h);
}

const SDL2pp::Rect &Camera::view_area() const
{
	return view;
}

SDL2pp::Rect Camera::search_area() const
{
	return SDL2pp::Rect(view.x - search_margin, view.y - search_margin,
			    view.w + 2 * search_margin,
			    view.h + 2 * search_margin);
}

TileRange Camera::tiles_in_search_area(int tile_px) const
{
	SDL2pp::Rect area = search_area();
	int map_tiles_w = map_width / tile_px;
	int map_tiles_h = map_height / tile_px;

	return TileRange{
		std::max(0, area.x / tile_px),
		std::max(0, area.y / tile_px),
		std::min(map_tiles_w - 1, (area.x + area.w - 1) / tile_px),
		std::min(map_tiles_h - 1, (area.y + area.h - 1) / tile_px),
	};
}

SDL2pp::Rect Camera::to_screen(const SDL2pp::Rect &world) const
{
	return SDL2pp::Rect(world.x - view.x, world.y - view.y, world.w,
			    world.h);
}

bool Camera::is_visible(const Drawable &item) const
{
	return view.Intersects(item.dst);
}

Drawable Camera::project(const Drawable &item) const
{
	Drawable on_screen = item;
	on_screen.dst = to_screen(item.dst);
	return on_screen;
}

SDL2pp::Point Camera::to_world(const SDL2pp::Point &screen) const
{
	return SDL2pp::Point(screen.x + view.x, screen.y + view.y);
}
