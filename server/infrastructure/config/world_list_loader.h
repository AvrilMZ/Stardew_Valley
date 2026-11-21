#ifndef WORLD_LIST_LOADER_H
#define WORLD_LIST_LOADER_H

#include <cstdint>
#include <string>
#include <vector>

#include "server/infrastructure/config/world_entry.h"

namespace infrastructure::config
{

/**
 * @brief Lee todos los mapas del editor de una carpeta, una sola vez.
 */
class WorldListLoader {
    public:
	/**
	 * @brief Lee cada .toml de la carpeta y arma la lista de mundos.
	 * Los archivos inválidos se ignoran con un aviso por std::cerr.
	 * El máximo de jugadores de cada mundo es el menor entre sus cabañas
	 * y max_players_limit (el de game.toml).
	 *
	 * @throws WorldLoadError si no quedó ningún mundo válido.
	 */
	std::vector<WorldEntry> load(const std::string &maps_dir,
				     uint32_t max_players_limit) const;
};

} // namespace infrastructure::config

#endif // WORLD_LIST_LOADER_H
