#include "dungeon_catalog.h"

namespace Dungeon = SpriteSizes::Dungeon;

DungeonCatalog::DungeonCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

Sprite DungeonCatalog::cut(const std::string &sheet,
			   const SpriteSizes::SheetRect &rect) const
{
	return factory.from_rect(sheet,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}

Sprite DungeonCatalog::spikes(bool active) const
{
	const std::string &sheet = active ? Sheets::SPIKES_UP :
					    Sheets::SPIKES_DOWN;
	return cut(sheet, Dungeon::SPIKES);
}

Sprite DungeonCatalog::flame(bool side, int frame) const
{
	if (side) {
		return cut(Sheets::FLAMES_SIDE.at(frame), Dungeon::FLAME_SIDE);
	}
	return cut(Sheets::FLAMES_DOWN.at(frame), Dungeon::FLAME_DOWN);
}

Sprite DungeonCatalog::open_chest() const
{
	return cut(Sheets::OPEN_CHEST, Dungeon::OPEN_CHEST);
}
