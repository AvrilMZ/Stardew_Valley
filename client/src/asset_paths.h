#ifndef __PATHS_H__
#define __PATHS_H__

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace AssetPaths
{

inline const std::string GAME_NAME = "Stardew_Valley";

// Looks for the relative path in the assets folder and returns the full path.
inline std::string getAssetsPath(const std::string &relative)
{
#ifdef USER_MODE
	const char *home = std::getenv("HOME");
	if (home == nullptr)
		throw std::runtime_error("HOME variable not defined");
	return std::string(home) + "/.local/share/" + GAME_NAME + "/client/" +
	       relative;
#else
	return std::string(SV_ASSETS_DIR) + "/" + relative;
#endif
}

} // namespace Paths

#endif //__PATHS_H__
