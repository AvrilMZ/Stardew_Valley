#ifndef __ITEM_CATALOG_H__
#define __ITEM_CATALOG_H__

#include <map>
#include <string>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/constants/sprite_sizes.h"

struct ItemIcon {
	std::string sheet;
	SpriteSizes::SheetRect rect;
};

// Sprite catalog for icons.
class ItemCatalog {
    private:
	SpriteFactory &factory;
	const std::map<std::string, ItemIcon> ICONS;

	ItemCatalog(const ItemCatalog &) = delete;
	ItemCatalog &operator=(const ItemCatalog &) = delete;

    public:
	explicit ItemCatalog(SpriteFactory &factory);

	bool has_icon(const std::string &item_id) const;
	Sprite icon(const std::string &item_id) const;

	~ItemCatalog() = default;
};

#endif //__ITEM_CATALOG_H__
