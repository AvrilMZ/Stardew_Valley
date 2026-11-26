#include "font_manager.h"

#include <stdexcept>

#include "client/src/asset_paths.h"

void FontManager::load(const std::string &path, int size)
{
	if (fonts.find({ path, size }) != fonts.end()) {
		return;
	}
	fonts.try_emplace({ path, size }, AssetPaths::getAssetsPath(path),
			  size);
}

SDL2pp::Font &FontManager::get(const std::string &path, int size)
{
	auto it = fonts.find({ path, size });
	if (it == fonts.end()) {
		throw std::runtime_error("Font not loaded: " + path + " at " +
					 std::to_string(size) + " px");
	}
	return it->second;
}
