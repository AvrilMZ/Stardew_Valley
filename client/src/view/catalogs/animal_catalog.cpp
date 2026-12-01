#include "animal_catalog.h"

#include <string>

#include "client/src/view/sprite_layout.h"

namespace Animals = SpriteSizes::Animals;

AnimalCatalog::AnimalCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

bool AnimalCatalog::has_species(const std::string &species) const
{
	return Animals::LOOKS.find(species) != Animals::LOOKS.end();
}

bool AnimalCatalog::is_flipped(const std::string &species,
			       common::Direction dir) const
{
	return Animals::LOOKS.at(species).facings.at(dir).flip;
}

Sprite AnimalCatalog::frame(const std::string &species, common::Direction dir,
			    int column) const
{
	const Animals::Look &look = Animals::LOOKS.at(species);
	int row = look.facings.at(dir).row;
	int size = look.cell_px;
	return factory.from_rect(look.sheet,
				 SDL2pp::Rect(column * size, row * size, size,
					      size));
}

Sprite AnimalCatalog::bubble() const
{
	const SpriteSizes::SheetRect &rect = SpriteSizes::Emotes::EMPTY_BUBBLE;
	return factory.from_rect(Sheets::EMOTES,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}
