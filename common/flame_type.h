#ifndef FLAME_TYPE_H
#define FLAME_TYPE_H

#include <cstdint>

/**
 * @brief Tipo de llama que puede lanzar una calavera.
 */
enum class FlameType : std::uint8_t {
	None,
	Blue,
	Green,
};

#endif // FLAME_TYPE_H
