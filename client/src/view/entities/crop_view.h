#ifndef __CROP_VIEW_H__
#define __CROP_VIEW_H__

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/crop_catalog.h"
#include "client/src/view/render/camera.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/SDL/canvas.h"

// Draws the tilled soil and gives the crops to the ZRenderer,
// so they are sorted with the players.
class CropView {
    private:
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;

	Canvas &canvas;
	const CropCatalog &catalog;

	SDL2pp::Rect soil_rect(const TilledTile &tile,
			       const Sprite &soil) const;
	SDL2pp::Rect crop_rect(const TilledTile &tile,
			       const Sprite &crop) const;

	bool is_flat_crop(const TilledTile &tile) const;
	bool is_tall_crop(const TilledTile &tile) const;

	Drawable soil_of(const TilledTile &tile) const;
	Drawable crop_of(const TilledTile &tile) const;
	void draw_on_screen(const Drawable &item, const Camera &camera);

	CropView(const CropView &) = delete;
	CropView &operator=(const CropView &) = delete;

    public:
	CropView(Canvas &canvas, const CropCatalog &catalog);

	void draw_soil(const MapState &map, const Camera &camera);
	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~CropView() = default;
};

#endif // __CROP_VIEW_H__
