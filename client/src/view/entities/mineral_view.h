#ifndef __MINERAL_VIEW_H__
#define __MINERAL_VIEW_H__

#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/mineral_catalog.h"
#include "client/src/view/render/drawable.h"

class MineralView {
    private:
	using MineralTile = Protocol::Server::Message::DTO::MineralTile;

	const MineralCatalog &catalog;

	SDL2pp::Rect mineral_rect(const MineralTile &tile,
				  const Sprite &rock) const;

	MineralView(const MineralView &) = delete;
	MineralView &operator=(const MineralView &) = delete;

    public:
	explicit MineralView(const MineralCatalog &catalog);

	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~MineralView() = default;
};

#endif // __MINERAL_VIEW_H__
