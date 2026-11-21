#ifndef KILL_CONDITION_H
#define KILL_CONDITION_H

#include <cstdint>

/**
 * @brief Condición extra que acota cómo se cumple un requisito de combate.
 */
enum class CommunityKillCondition : std::uint8_t {
	None,
	ConsecutiveRooms, // Esqueletos
	SamePair, // Vampiros
	SameGroup, // Orcos
	NoDamageInRoom, // Calaveras
};

#endif // KILL_CONDITION_H
