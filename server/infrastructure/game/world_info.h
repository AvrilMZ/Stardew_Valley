#ifndef WORLD_INFO_H
#define WORLD_INFO_H

#include <cstdint>
#include <string>

namespace infrastructure::game
{

/**
 * @brief Almacena la información de un mundo disponible que se muestra
 * al crear una partida (nombre y máximo de jugadores).
 */
struct WorldInfo {
	std::string name;
	uint32_t max_players;
};

} // namespace infrastructure::game

#endif // WORLD_INFO_H
