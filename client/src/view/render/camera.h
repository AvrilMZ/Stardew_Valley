#ifndef __CAMERA_H__
#define __CAMERA_H__

#include <SDL2pp/SDL2pp.hh>

// Part of the world (in pixels) that is visible on screen.
class Camera {
    private:
	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;
	int map_width = 0;
	int map_height = 0;

    public:
	Camera(int screen_width, int screen_height);

	void set_screen_size(int screen_width, int screen_height);
	void set_map_size(int map_w, int map_h);

	void follow(int target_x, int target_y);

	// World rectangle -> screen rectangle.
	SDL2pp::Rect to_screen(const SDL2pp::Rect &world) const;

	bool is_visible(const SDL2pp::Rect &world) const;
};

#endif // __CAMERA_H__
