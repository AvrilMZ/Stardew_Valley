//
// Created by avrilmz on 11/16/26.
//

#ifndef STARDEW_VALLEY_COMBAT_H
#define STARDEW_VALLEY_COMBAT_H
#include <cstdint>

namespace domain::enemy
{
/**
 * @brief Resultado de resolver un ataque contra un objetivo.
 */
struct AttackOutcome {
	bool hit{ false };
	bool target_died{ false };
	std::int32_t damage_dealt{ 0 };
	std::int32_t gold_reward{ 0 };
};

/**
 * @brief Efectos que devuelve la muerte de un enemigo.
 */
struct DeathResolution {
	double revive_seconds{ 0.0 };
	bool request_blood_effect{ false };
	bool frenzy_partner{ false };
	std::int32_t gold_reward{ 0 };
};
} // namespace domain::enemy

#endif //STARDEW_VALLEY_COMBAT_H
