#include "texture_manager.h"
#include "../../asset_paths.h"

TextureManager::TextureManager(SDL2pp::Renderer &rdr)
	: renderer(rdr)
{
}

SDL2pp::Texture &TextureManager::get(const std::string &relative)
{
	auto it = textures.find(relative);
	if (it != textures.end()) {
		return it->second;
	}
	return textures
		.try_emplace(relative, renderer,
			     AssetPaths::getAssetsPath(relative))
		.first->second;
}
