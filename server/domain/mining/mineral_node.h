//
// Minerales incrustados en las piedras de la caverna.
//

#ifndef STARDEW_VALLEY_MINERAL_NODE_H
#define STARDEW_VALLEY_MINERAL_NODE_H

#include <cstdint>

#include "server/core/types.h"

namespace domain::mining
{
/**
 * @brief Piedra con un mineral incrustado.
 *
 * Cada golpe con el pico descuenta los golpes restantes. Cuando llega a cero
 * la piedra se rompe y el mineral puede obtenerse.
 */
struct MineralNode {
	core::ItemId mineral_id{};
	std::int32_t hits_remaining{ 1 };
};
} // namespace domain::mining

#endif // STARDEW_VALLEY_MINERAL_NODE_H
