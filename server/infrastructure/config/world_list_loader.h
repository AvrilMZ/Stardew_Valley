#ifndef WORLD_LIST_LOADER_H
#define WORLD_LIST_LOADER_H

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "server/infrastructure/config/world_entry.h"

#include <optional>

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
 * @brief Lee sólo la metadata de los mapas del editor de una carpeta.
 *
 * No se construye el documento TOML completo: se recorren las líneas hasta
 * encontrar la sección `[world]`. El contenido del mapa se valida y se carga
 * recién cuando se crea una partida con ese mundo.
 */
class WorldListLoader final {
    public:
	WorldListLoader() = default;

	/**
	 * @brief Lee la sección `[world]` de cada .toml de la carpeta y arma
	 * la lista de mundos. Los archivos sin metadata válida se ignoran.
	 *
	 * @throws WorldLoadError si no quedó ningún mundo válido.
	 */
	[[nodiscard]] std::vector<WorldEntry>
	load(const std::string &maps_dir, uint32_t max_players_limit) const;

	WorldListLoader(const WorldListLoader &) = delete;
	WorldListLoader &operator=(const WorldListLoader &) = delete;

    private:
	struct WorldMetadata {
		std::string name;
		uint32_t max_players;
	};

	[[nodiscard]] std::optional<WorldMetadata>
	read_metadata(const std::string &path) const;
};

} // namespace infrastructure::config

#endif // WORLD_LIST_LOADER_H
