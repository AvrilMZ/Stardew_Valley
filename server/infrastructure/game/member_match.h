#ifndef MEMBER_MATCH_H
#define MEMBER_MATCH_H

#include "match_info.h"
#include "common/customization/character.h"

namespace infrastructure::game
{

/**
 * @brief Almacena la información de una partida y de un
 * jugador dentro de ella (nombre y apariencia).
 */
struct MemberMatch {
	MatchInfo info;
	Customization::Character character;
};

} // namespace infrastructure::game

#endif // MEMBER_MATCH_H
