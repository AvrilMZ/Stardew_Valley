#include "texture_manager.h"

#include <stdexcept>

#include "common/asset_paths.h"

TextureManager::TextureManager(SDL2pp::Renderer &rdr)
	: renderer(rdr)
{
}

void TextureManager::load(const std::string &sheet)
{
	if (textures.find(sheet) != textures.end()) {
		return;
	}
	textures.try_emplace(sheet, renderer, AssetPaths::getAssetsPath(sheet));
}

SDL2pp::Texture &TextureManager::get(const std::string &sheet)
{
	auto it = textures.find(sheet);
	if (it == textures.end()) {
		throw std::runtime_error("Texture not loaded: " + sheet);
	}
	return it->second;
}
