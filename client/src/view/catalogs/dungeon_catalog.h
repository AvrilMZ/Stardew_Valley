#ifndef __DUNGEON_CATALOG_H__
#define __DUNGEON_CATALOG_H__

#include <string>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/constants/sprite_sizes.h"

// Sprite catalog for the dungeon: floor spikes, wall flames and open chests.
class DungeonCatalog {
    private:
	SpriteFactory &factory;

	Sprite cut(const std::string &sheet,
		   const SpriteSizes::SheetRect &rect) const;

	DungeonCatalog(const DungeonCatalog &) = delete;
	DungeonCatalog &operator=(const DungeonCatalog &) = delete;

    public:
	explicit DungeonCatalog(SpriteFactory &factory);

	// Spikes up while the trap hurts, holes in the floor while it doesn't.
	Sprite spikes(bool active) const;
	// Frame of the burning flame: going to the side or down.
	Sprite flame(bool side, int frame) const;
	Sprite open_chest() const;

	~DungeonCatalog() = default;
};

#endif // __DUNGEON_CATALOG_H__
