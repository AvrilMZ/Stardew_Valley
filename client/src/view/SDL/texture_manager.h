#ifndef __TEXTURE_MANAGER_H__
#define __TEXTURE_MANAGER_H__

#include <SDL2pp/SDL2pp.hh>

#include <string>
#include <unordered_map>

// Owns every texture of the game. Maps asset paths to SDL2pp::Texture objects.
class TextureManager {
    private:
	SDL2pp::Renderer &renderer;
	std::unordered_map<std::string, SDL2pp::Texture> textures;

	TextureManager(const TextureManager &) = delete;
	TextureManager &operator=(const TextureManager &) = delete;

    public:
	explicit TextureManager(SDL2pp::Renderer &rdr);

	// Reads the sheet from disk, if it wasn't loaded yet.
	void load(const std::string &sheet);
	// Only for sheets already loaded.
	SDL2pp::Texture &get(const std::string &sheet);

	~TextureManager() = default;
};

#endif //__TEXTURE_MANAGER_H__
