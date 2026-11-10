#include "sprite_factory.h"

#include "client/src/view/sprite_layout.h"

using Tiles::TILE_PX;

SpriteFactory::SpriteFactory(TextureManager &texture_manager)
	: texture_manager(texture_manager)
{
}

Sprite SpriteFactory::from_rect(const std::string &sheet,
				const SDL2pp::Rect &src)
{
	return Sprite{ texture_manager.get(sheet), src };
}

Sprite SpriteFactory::tile(const std::string &sheet, int col, int row)
{
	SDL2pp::Rect src(col * TILE_PX, row * TILE_PX, TILE_PX, TILE_PX);
	return from_rect(sheet, src);
}
