#ifndef __CAMERA_H__
#define __CAMERA_H__

#include <SDL2pp/SDL2pp.hh>

#include "drawable.h"

struct TileRange {
	int first_x;
	int first_y;
	int last_x;
	int last_y;
};

// Part of the world (in pixels) that is visible on screen.
class Camera {
    private:
	SDL2pp::Rect view;
	int search_margin;
	int map_width;
	int map_height;

	int clamp_axis(int position, int map_size, int screen_size) const;
	void clamp_to_map();

    public:
	Camera(int screen_width, int screen_height, int search_margin_px);

	void set_screen_size(int screen_width, int screen_height);
	void set_map_size(int map_w, int map_h);

	void follow(int target_x, int target_y);

	// what is drawn: screen size
	const SDL2pp::Rect &view_area() const;

	// added margin to view area. Used to look for what might have to be drawn.
	SDL2pp::Rect search_area() const;

	TileRange tiles_in_search_area(int tile_px) const;

	bool is_visible(const Drawable &item) const;
	// The item moved to screen coordinates.
	Drawable project(const Drawable &item) const;
	SDL2pp::Rect to_screen(const SDL2pp::Rect &world) const;

	SDL2pp::Point to_world(const SDL2pp::Point &screen) const;
};

#endif // __CAMERA_H__
