#ifndef COMMUNITY_REQUIREMENT_KIND_H
#define COMMUNITY_REQUIREMENT_KIND_H

#include <cstdint>

/**
 * @brief Tipo de requisito de un set del centro comunitario.
 *
 * Determina qué acción puede hacer avanzar el requisito: donar un ítem,
 * donar oro, derrotar enemigos o sobrevivir a ellos.
 */
enum class CommunityRequirementKind : uint8_t {
	Item,
	DonateGold,
	KillEnemy,
	SurviveEnemy,
};

#endif // COMMUNITY_REQUIREMENT
