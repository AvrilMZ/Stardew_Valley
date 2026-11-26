#ifndef __RESOURCES_H__
#define __RESOURCES_H__

#include <string>
#include <vector>

#include "SDL/font_manager.h"
#include "SDL/texture_manager.h"

// Loads every resource of the game before the game loop. Nothing is
// read from disk while playing.
class Resources {
    private:
	// Sheets used on their own by the catalogs.
	std::vector<std::string> loose_sheets() const;
	// One sheet for each kind of tile of the map.
	std::vector<std::string> map_sheets() const;
	// One sheet for each animation of each enemy.
	std::vector<std::string> enemy_sheets() const;
	// One file for each frame of the dungeon traps and chests, and of the
	// gold coin.
	std::vector<std::string> dungeon_sheets() const;
	void load_all(TextureManager &textures,
		      const std::vector<std::string> &sheets) const;
	// Every font of the HUD, at each size it is used at.
	void load_fonts(FontManager &fonts) const;

	Resources(const Resources &) = delete;
	Resources &operator=(const Resources &) = delete;

    public:
	Resources() = default;

	void init(TextureManager &textures, FontManager &fonts) const;

	~Resources() = default;
};

#endif // __RESOURCES_H__
