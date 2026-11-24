#ifndef __FONT_MANAGER_H__
#define __FONT_MANAGER_H__

#include <map>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

// Owns every font of the game, once for each size it is used at.
class FontManager {
    private:
	std::map<std::pair<std::string, int>, SDL2pp::Font> fonts;

	FontManager(const FontManager &) = delete;
	FontManager &operator=(const FontManager &) = delete;

    public:
	FontManager() = default;

	// Reads the font from disk, if it wasn't loaded yet at that size.
	void load(const std::string &path, int size);
	// Only for fonts already loaded.
	SDL2pp::Font &get(const std::string &path, int size);

	~FontManager() = default;
};

#endif // __FONT_MANAGER_H__
