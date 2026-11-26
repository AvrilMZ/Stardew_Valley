#ifndef __DUNGEON_VIEW_H__
#define __DUNGEON_VIEW_H__

#include <cstdint>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/map_state.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/dungeon_catalog.h"
#include "client/src/view/render/drawable.h"

// Gives the traps and the opened chests of the dungeon to the WorldLayer.
// Closed chests are part of the map, an open one is drawn over them.
class DungeonView {
    private:
	using TrapState = Protocol::Server::Message::DTO::TrapState;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;

	const DungeonCatalog &catalog;
	Animation flame_anim;

	// Top-left corner of a tile, in world pixels.
	SDL2pp::Rect at_tile(const Sprite &sprite,
			     const math::Coordinate &tile) const;

	Drawable spikes_of(const TrapState &trap) const;
	Drawable flame_of(const TrapState &trap) const;
	Drawable open_chest_of(const DungeonChestState &chest) const;

	DungeonView(const DungeonView &) = delete;
	DungeonView &operator=(const DungeonView &) = delete;

    public:
	explicit DungeonView(const DungeonCatalog &catalog);

	// Advances the animation of the flames.
	void update(uint64_t it);
	// Floor spikes: flat, drawn under everything else.
	void collect_floor(const MapState &map,
			   std::vector<Drawable> &out) const;
	// Burning flames and open chests: sorted by depth with the rest.
	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~DungeonView() = default;
};

#endif // __DUNGEON_VIEW_H__
