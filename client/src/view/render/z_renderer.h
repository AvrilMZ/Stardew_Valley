#ifndef __Z_RENDERER_H__
#define __Z_RENDERER_H__

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "camera.h"
#include "drawable.h"
#include "client/src/view/SDL/canvas.h"

// Painter's algorithm: draws elements from back to front.
class ZRenderer {
    private:
	Canvas &canvas;
	std::vector<Drawable> statics;

	void draw(const Drawable &item, const Camera &camera);
	std::size_t draw_moving_behind(const std::vector<Drawable> &moving,
				       std::size_t next, const Drawable &limit,
				       const Camera &camera);
	void draw_remaining(const std::vector<Drawable> &moving,
			    std::size_t next, const Camera &camera);

    public:
	explicit ZRenderer(Canvas &canvas);

	// Elements from the map, sorted only once and drawn first.
	void set_statics(std::vector<Drawable> items);

	void render_in_z_order(std::vector<Drawable> &moving,
			       const Camera &camera);

	~ZRenderer() = default;
};

#endif // __Z_RENDERER_H__
