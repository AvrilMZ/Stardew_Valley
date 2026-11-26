#ifndef __DECORATION_CATALOG_H__
#define __DECORATION_CATALOG_H__

#include <map>
#include <string>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/view_constants.h"

struct DecorationSprite {
	std::string sheet;
	SpriteSizes::SheetRect rect;
};

// Sprite catalog for the furniture placed on the map.
class DecorationCatalog {
    private:
	SpriteFactory &factory;
	const std::map<std::string, DecorationSprite> DECORATIONS;

	DecorationCatalog(const DecorationCatalog &) = delete;
	DecorationCatalog &operator=(const DecorationCatalog &) = delete;

    public:
	explicit DecorationCatalog(SpriteFactory &factory);

	bool has_decoration(const std::string &item_id) const;
	Sprite sprite(const std::string &item_id) const;

	~DecorationCatalog() = default;
};

#endif // __DECORATION_CATALOG_H__
