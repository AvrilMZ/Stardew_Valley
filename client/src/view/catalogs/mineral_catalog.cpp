#include "mineral_catalog.h"

namespace OreRocks = SpriteSizes::OreRocks;

MineralCatalog::MineralCatalog(SpriteFactory &factory)
	: factory(factory)
	, ROCKS({
		  { "silver", OreRocks::SILVER },
		  { "coal", OreRocks::COAL },
		  { "lapis_lazuli", OreRocks::LAPIS_LAZULI },
		  { "gold", OreRocks::GOLD },
	  })
{
}

bool MineralCatalog::has_mineral(const std::string &id) const
{
	return ROCKS.find(id) != ROCKS.end();
}

Sprite MineralCatalog::rock(const std::string &id) const
{
	const SpriteSizes::SheetRect &rect = ROCKS.at(id);
	return factory.from_rect(Sheets::ORE,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}
