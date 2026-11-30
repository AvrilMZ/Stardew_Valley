#ifndef WORLD_ENTRY_H
#define WORLD_ENTRY_H

#include <cstdint>
#include <string>

namespace infrastructure::config
{
/**
 * @brief Metadata de un mundo exportado por el editor, disponible apenas
 * arranca el servidor. El TOML completo se lee recién al crear una partida.
 */
struct WorldEntry {
	std::string name; // [world] name
	uint32_t max_players; // [world] max_players (capacidad declarada)
	std::string path; // archivo .toml del mundo
};

} // namespace infrastructure::config

#endif // WORLD_ENTRY_H
