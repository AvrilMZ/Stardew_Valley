#include "dungeon_view.h"

#include "client/src/view/sprite_layout.h"

namespace Dungeon = SpriteSizes::Dungeon;

using Tiles::tile_to_px;

DungeonView::DungeonView(const DungeonCatalog &catalog)
	: catalog(catalog)
	, flame_anim(Dungeon::FLAME_FRAMES, Dungeon::FLAME_STEP_MS, FPS)
{
}

SDL2pp::Rect DungeonView::at_tile(const Sprite &sprite,
				  const math::Coordinate &tile) const
{
	return Tiles::place_at(sprite, tile_to_px(tile.x), tile_to_px(tile.y));
}

Drawable DungeonView::spikes_of(const TrapState &trap) const
{
	Sprite spikes = catalog.spikes(trap.active);
	return Drawable(spikes, at_tile(spikes, trap.coordinate));
}

// Starts on the wall and goes down over the tile below it.
Drawable DungeonView::flame_of(const TrapState &trap) const
{
	Sprite flame = catalog.flame(flame_anim.current_frame());
	return Drawable(flame, at_tile(flame, trap.coordinate));
}

Drawable DungeonView::open_chest_of(const DungeonChestState &chest) const
{
	Sprite open = catalog.open_chest();
	return Drawable(open, at_tile(open, chest.coordinate));
}

void DungeonView::update(uint64_t it)
{
	flame_anim.update(it);
}

void DungeonView::collect_floor(const MapState &map,
				std::vector<Drawable> &out) const
{
	for (const TrapState &trap : map.get_traps()) {
		if (trap.type == TrapType::FloorSpikes) {
			out.push_back(spikes_of(trap));
		}
	}
}

void DungeonView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const TrapState &trap : map.get_traps()) {
		if (trap.type == TrapType::WallFlamethrower && trap.active) {
			out.push_back(flame_of(trap));
		}
	}
	for (const DungeonChestState &chest : map.get_dungeon_chests()) {
		if (chest.opened) {
			out.push_back(open_chest_of(chest));
		}
	}
}
