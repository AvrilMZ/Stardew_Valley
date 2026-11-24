#ifndef WORLD_ENTRY_H
#define WORLD_ENTRY_H

#include <cstdint>
#include <string>

#include <toml++/toml.hpp>

namespace infrastructure::config
{

/**
 * @brief Un mundo creado con el editor, leído una sola vez al arrancar
 * el server.
 */
struct WorldEntry {
	std::string name; // [world] name
	uint32_t max_players; // [world] max_players (cantidad de cabañas)
	std::string path; // archivo, solo para mensajes de error
	toml::table root; // el archivo ya leído
};

} // namespace infrastructure::config

#endif // WORLD_ENTRY_H
