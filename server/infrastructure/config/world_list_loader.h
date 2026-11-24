#ifndef WORLD_LIST_LOADER_H
#define WORLD_LIST_LOADER_H

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "server/infrastructure/config/world_entry.h"

namespace infrastructure::config
{

/**
 * @brief Error producido al buscar o cargar mundos del editor.
 */
class WorldLoadError final : public std::runtime_error {
    public:
	explicit WorldLoadError(const std::string &message)
		: std::runtime_error(message)
	{
	}
};

/**
 * @brief Lee todos los mapas del editor de una carpeta, una sola vez.
 */
class WorldListLoader final {
    public:
	WorldListLoader() = default;

	/**
	 * @brief Lee cada .toml de la carpeta y arma la lista de mundos.
	 *
	 * @throws WorldLoadError si no quedó ningún mundo válido.
	 */
	[[nodiscard]] std::vector<WorldEntry>
	load(const std::string &maps_dir, uint32_t max_players_limit) const;

	WorldListLoader(const WorldListLoader &) = delete;
	WorldListLoader &operator=(const WorldListLoader &) = delete;
};

} // namespace infrastructure::config

#endif // WORLD_LIST_LOADER_H
