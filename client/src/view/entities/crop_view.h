#ifndef __CROP_VIEW_H__
#define __CROP_VIEW_H__

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/crop_catalog.h"
#include "client/src/view/render/drawable.h"

// Gives the tilled soil and the crops to the WorldLayer: the grown ones are
// sorted with the players.
class CropView {
    private:
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;

	const CropCatalog &catalog;

	SDL2pp::Rect soil_rect(const TilledTile &tile,
			       const Sprite &soil) const;
	SDL2pp::Rect crop_rect(const TilledTile &tile,
			       const Sprite &crop) const;

	bool is_flat_crop(const TilledTile &tile) const;
	bool is_tall_crop(const TilledTile &tile) const;

	Drawable soil_of(const TilledTile &tile) const;
	Drawable crop_of(const TilledTile &tile) const;

	CropView(const CropView &) = delete;
	CropView &operator=(const CropView &) = delete;

    public:
	explicit CropView(const CropCatalog &catalog);

	// Tilled soil and young crops: flat, drawn under everything else.
	void collect_soil(const MapState &map,
			  std::vector<Drawable> &out) const;
	// Grown crops: sorted by depth with the rest of the world.
	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~CropView() = default;
};

#endif // __CROP_VIEW_H__
