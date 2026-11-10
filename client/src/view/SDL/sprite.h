#ifndef __SPRITE_H__
#define __SPRITE_H__

#include <functional>

#include <SDL2pp/SDL2pp.hh>

// Sprite: texture + source rectangle (portion to be drawn).
// reference_wrapper instead of a plain reference so a Sprite can be assigned,
// which sorting needs. The TextureManager owns the texture.
struct Sprite {
	std::reference_wrapper<SDL2pp::Texture> texture;
	SDL2pp::Rect src;
};

#endif // __SPRITE_H__
