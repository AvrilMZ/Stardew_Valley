#ifndef __TEXTURE_MANAGER_H__
#define __TEXTURE_MANAGER_H__

#include <SDL2pp/SDL2pp.hh>
#include <SDL2/SDL.h>

#include <string>
#include <unordered_map>

// Loads and manages textures. Maps asset paths to SDL2pp::Texture objects.
class TextureManager {
    private:
	TextureManager(const TextureManager &) = delete;
	TextureManager &operator=(const TextureManager &) = delete;

	SDL2pp::Renderer &renderer;
	std::unordered_map<std::string, SDL2pp::Texture> textures;

    public:
	explicit TextureManager(SDL2pp::Renderer &rdr);

	SDL2pp::Texture &get(const std::string &relative);

	~TextureManager() = default;
};

#endif //__TEXTURE_MANAGER_H__
