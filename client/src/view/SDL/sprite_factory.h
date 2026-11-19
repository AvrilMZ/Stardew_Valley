#ifndef __SPRITE_FACTORY_H__
#define __SPRITE_FACTORY_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "texture_manager.h"
#include "sprite.h"

// Creates sprites: cuts a part of a sheet loaded by the TextureManager.

class SpriteFactory {
    private:
	TextureManager &texture_manager;

	SpriteFactory(const SpriteFactory &) = delete;
	SpriteFactory &operator=(const SpriteFactory &) = delete;

    public:
	explicit SpriteFactory(TextureManager &texture_manager);

	Sprite from_rect(const std::string &sheet, const SDL2pp::Rect &src);
	Sprite tile(const std::string &sheet, int col, int row);

	~SpriteFactory() = default;
};

#endif // __SPRITE_FACTORY_H__
