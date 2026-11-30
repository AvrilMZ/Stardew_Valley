#ifndef MAP_TYPE_H
#define MAP_TYPE_H

#include <cstdint>

/**
 * @brief Tipo de un mapa del mundo. Lo usan el server (para saber qué se
 * puede hacer en cada mapa) y el cliente (para dibujar el mapa general).
 */
enum class MapType : std::uint8_t { Farm, HomeInterior, Town, Cavern };

#endif // MAP_TYPE_H
