#ifndef __MINERAL_CATALOG_H__
#define __MINERAL_CATALOG_H__

#include <map>
#include <string>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/constants/sprite_sizes.h"

// Sprite catalog for different ore types.
class MineralCatalog {
    private:
	SpriteFactory &factory;
	const std::map<std::string, SpriteSizes::SheetRect> ROCKS;

	MineralCatalog(const MineralCatalog &) = delete;
	MineralCatalog &operator=(const MineralCatalog &) = delete;

    public:
	explicit MineralCatalog(SpriteFactory &factory);

	bool has_mineral(const std::string &id) const;
	Sprite rock(const std::string &id) const;

	~MineralCatalog() = default;
};

#endif // __MINERAL_CATALOG_H__
