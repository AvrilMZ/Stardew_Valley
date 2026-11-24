#include "world_list_loader.h"

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace infrastructure::config
{
std::vector<WorldEntry>
WorldListLoader::load(const std::string &maps_dir,
		      const uint32_t max_players_limit) const
{
	std::vector<WorldEntry> worlds;
	for (const auto &file : std::filesystem::directory_iterator(maps_dir)) {
		if (file.path().extension() != ".toml") {
			continue;
		}
		const std::string path = file.path().string();

		toml::table root;
		try {
			root = toml::parse_file(path);
		} catch (const toml::parse_error &) {
			std::cerr << "Mapa ignorado (TOML inválido): " << path
				  << std::endl;
			continue;
		}

		const std::optional<std::string> name =
			root["world"]["name"].value<std::string>();
		const std::optional<uint32_t> max_players =
			root["world"]["max_players"].value<uint32_t>();
		if (!name.has_value() || !max_players.has_value() ||
		    max_players.value() == 0) {
			std::cerr << "Mapa ignorado (falta [world]): " << path
				  << std::endl;
			continue;
		}

		uint32_t limit = max_players.value();
		if (limit > max_players_limit) {
			limit = max_players_limit;
		}
		worlds.push_back(WorldEntry{ .name = name.value(),
					     .max_players = limit,
					     .path = path,
					     .root = std::move(root) });
	}
	if (worlds.empty()) {
		throw WorldLoadError("No hay mapas válidos en " + maps_dir);
	}
	return worlds;
}

} // namespace infrastructure::config
