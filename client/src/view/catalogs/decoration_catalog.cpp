#include "decoration_catalog.h"

#include <string>

namespace Decorations = SpriteSizes::Decorations;

DecorationCatalog::DecorationCatalog(SpriteFactory &factory)
	: factory(factory)
	, DECORATIONS({
		  { "chest", { Sheets::CRAFTABLES, Decorations::CHEST } },
		  { "chair", { Sheets::FURNITURE, Decorations::CHAIR } },
		  { "lamp", { Sheets::FURNITURE, Decorations::LAMP } },
		  { "house_plant",
		    { Sheets::FURNITURE, Decorations::HOUSE_PLANT } },
		  { "small_plant",
		    { Sheets::FURNITURE, Decorations::SMALL_PLANT } },
		  { "fern", { Sheets::FURNITURE, Decorations::FERN } },
		  { "potted_cactus",
		    { Sheets::FURNITURE, Decorations::POTTED_CACTUS } },
		  { "bonsai", { Sheets::FURNITURE, Decorations::BONSAI } },
		  { "potted_pine",
		    { Sheets::FURNITURE, Decorations::POTTED_PINE } },
		  { "cactus", { Sheets::FURNITURE, Decorations::CACTUS } },
		  { "palm", { Sheets::FURNITURE, Decorations::PALM } },
		  { "sunflower",
		    { Sheets::FURNITURE, Decorations::SUNFLOWER } },
		  { "sunflower_vase",
		    { Sheets::FURNITURE, Decorations::SUNFLOWER_VASE } },
		  { "skeleton_statue",
		    { Sheets::FURNITURE, Decorations::SKELETON_STATUE } },
		  { "tiki_statue",
		    { Sheets::FURNITURE, Decorations::TIKI_STATUE } },
		  { "christmas_tree",
		    { Sheets::FURNITURE, Decorations::CHRISTMAS_TREE } },
		  { "birdhouse",
		    { Sheets::FURNITURE, Decorations::BIRDHOUSE } },
		  { "coat_rack",
		    { Sheets::FURNITURE, Decorations::COAT_RACK } },
		  { "globe", { Sheets::FURNITURE, Decorations::GLOBE } },
		  { "crystal", { Sheets::FURNITURE, Decorations::CRYSTAL } },
		  { "street_lamp",
		    { Sheets::FURNITURE, Decorations::STREET_LAMP } },
		  { "table_lamp",
		    { Sheets::FURNITURE, Decorations::TABLE_LAMP } },
		  { "lantern", { Sheets::FURNITURE, Decorations::LANTERN } },
		  { "mushroom_lamp",
		    { Sheets::FURNITURE, Decorations::MUSHROOM_LAMP } },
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

Sprite DecorationCatalog::chest_lid(int frame) const
{
	return factory.from_rect(Sheets::CRAFTABLES,
				 SDL2pp::Rect(frame * Decorations::CHEST_LID_W,
					      Decorations::CHEST_LID_Y,
					      Decorations::CHEST_LID_W,
					      Decorations::CHEST_LID_H));
}
