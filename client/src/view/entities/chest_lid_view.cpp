#include "chest_lid_view.h"

#include <vector>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/tiles.h"
#include "common/config.h"

namespace Decorations = SpriteSizes::Decorations;

ChestLidView::ChestLidView(const DecorationCatalog &catalog)
	: catalog(catalog)
	, closing(false)
	, was_open(false)
	, tile(0, 0)
{
}

void ChestLidView::start(const std::vector<int> &frames)
{
	lid.emplace(frames, Decorations::CHEST_LID_STEP_MS, FPS, false);
}

void ChestLidView::follow(const ChestState &chest)
{
	bool open = chest.is_open();
	if (open && !was_open) {
		tile = chest.tile();
		closing = false;
		start(Decorations::CHEST_LID_OPENING);
	} else if (!open && was_open) {
		closing = true;
		start(Decorations::CHEST_LID_CLOSING);
	}
	was_open = open;
}

void ChestLidView::update(const ChestState &chest, uint64_t it)
{
	follow(chest);
	if (!lid.has_value()) {
		return;
	}
	lid.value().update(it);
	if (closing && lid.value().finished()) {
		lid.reset();
	}
}

// Same place as the chest, and sorted just in front of it so it covers it.
void ChestLidView::collect(std::vector<Drawable> &out) const
{
	if (!lid.has_value()) {
		return;
	}
	Sprite sprite = catalog.chest_lid(lid.value().current_frame());
	int tile_x = Tiles::tile_to_px(tile.x);
	int tile_y = Tiles::tile_to_px(tile.y);
	SDL2pp::Rect dst = Tiles::place_on_feet(sprite,
						tile_x + Tiles::PX_PER_TILE / 2,
						tile_y + Tiles::PX_PER_TILE);
	Drawable drawable(sprite, dst);
	drawable.sort_y = dst.y + dst.h + 1;
	out.push_back(drawable);
}
