//
// Estadísticas iniciales de un enemigo, separadas de la configuración.
//

#ifndef STARDEW_VALLEY_ENEMY_STATS_H
#define STARDEW_VALLEY_ENEMY_STATS_H

#include <cstdint>

#include "common/flame_type.h"

namespace domain::enemy
{
/**
 * @brief Valores con los que nace un enemigo.
 */
struct EnemyStats {
	std::int32_t health{ 0 };
	std::int32_t damage{ 0 };
	double speed_multiplier{ 1.0 };
	FlameType flame{ FlameType::None };
};
} // namespace domain::enemy

#endif // STARDEW_VALLEY_ENEMY_STATS_H
