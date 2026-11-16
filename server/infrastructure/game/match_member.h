#ifndef MATCH_MEMBER_H
#define MATCH_MEMBER_H

#include "server/core/types.h"
#include "common/customization/character.h"

namespace infrastructure::game
{

/**
 * @brief Almacena la información de un miembro de la partida,
 * tanto su ID dentro de la partida como su nombre y apariencia.
 */
struct MatchMember {
	core::PlayerId id;
	Customization::Character character;
};

} // namespace infrastructure::game

#endif // MATCH_MEMBER_H
