#ifndef COMMON_ASSET_PATHS_H_
#define COMMON_ASSET_PATHS_H_

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace AssetPaths
{

inline const std::string GAME_NAME = "stardew_valley";

// Shared by client and editor: resolves a path relative to the assets folder.
inline std::string getAssetsPath(const std::string &relative)
{
#ifdef USER_MODE
	const char *home = std::getenv("HOME");
	if (home == nullptr)
		throw std::runtime_error("HOME variable not defined");
	return std::string(home) + "/.local/share/" + GAME_NAME + "/assets/" +
	       relative;
#else
	return std::string(SV_ASSETS_DIR) + "/" + relative;
#endif
}

} // namespace AssetPaths

#endif // COMMON_ASSET_PATHS_H_
