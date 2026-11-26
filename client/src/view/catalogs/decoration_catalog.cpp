#include "decoration_catalog.h"

namespace Decorations = SpriteSizes::Decorations;

DecorationCatalog::DecorationCatalog(SpriteFactory &factory)
	: factory(factory)
	, DECORATIONS({
		  { "chest", { Sheets::CRAFTABLES, Decorations::CHEST } },
		  { "chair", { Sheets::FURNITURE, Decorations::CHAIR } },
		  { "lamp", { Sheets::FURNITURE, Decorations::LAMP } },
	  })
{
}

bool DecorationCatalog::has_decoration(const std::string &item_id) const
{
	return DECORATIONS.find(item_id) != DECORATIONS.end();
}

Sprite DecorationCatalog::sprite(const std::string &item_id) const
{
	const DecorationSprite &decoration = DECORATIONS.at(item_id);
	return factory.from_rect(
		decoration.sheet,
		SDL2pp::Rect(decoration.rect.x, decoration.rect.y,
			     decoration.rect.w, decoration.rect.h));
}
