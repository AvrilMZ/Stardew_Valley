#ifndef __MAP_MINIATURE_H__
#define __MAP_MINIATURE_H__

#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/map_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/decoration_catalog.h"
#include "client/src/view/catalogs/map_catalog.h"
#include "client/src/view/entities/map_view.h"
#include "client/src/view/render/drawable.h"

// A whole map drawn once on a texture, to be shown small on the world
// map. Only the ground and what doesn't move: no players, crops or animals.
class MapMiniature {
    private:
	Canvas &canvas;
	MapView map_view;
	std::optional<SDL2pp::Texture> texture;

	// From world pixels, scaled up, to pixels of the sheets.
	Drawable unscaled(const Drawable &item) const;
	void draw_all(const std::vector<Drawable> &items);
	std::vector<Drawable> statics_in_z_order() const;

	MapMiniature(const MapMiniature &) = delete;
	MapMiniature &operator=(const MapMiniature &) = delete;

    public:
	MapMiniature(Canvas &canvas, const MapCatalog &maps,
		     const DecorationCatalog &decorations);

	void render(const MapState &map);
	bool ready() const;

	void draw(const SDL2pp::Rect &area);

	~MapMiniature() = default;
};

#endif // __MAP_MINIATURE_H__
