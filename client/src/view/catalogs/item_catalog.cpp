#include "item_catalog.h"

#include "client/src/view/sprite_layout.h"

namespace ItemIcons = SpriteSizes::ItemIcons;

ItemCatalog::ItemCatalog(SpriteFactory &factory)
	: factory(factory)
	, ICONS({
		  { "shovel", { Sheets::TOOLS, ItemIcons::SHOVEL } },
		  { "watering_can",
		    { Sheets::TOOLS, ItemIcons::WATERING_CAN } },
		  { "pickaxe", { Sheets::TOOLS, ItemIcons::PICKAXE } },
		  { "sword", { Sheets::WEAPONS, ItemIcons::SWORD } },
	  })
{
}

bool ItemCatalog::has_icon(const std::string &item_id) const
{
	return ICONS.find(item_id) != ICONS.end();
}

Sprite ItemCatalog::icon(const std::string &item_id) const
{
	const ItemIcon &icon = ICONS.at(item_id);
	return factory.tile(icon.sheet, icon.cell.col, icon.cell.row);
}
