#ifndef MATCH_MEMBER_H
#define MATCH_MEMBER_H

#include "server/core/types.h"
#include "common/customization/character.h"

namespace infrastructure::game
{

struct MatchMember {
	core::PlayerId id;
	Customization::Character character;
};

} // namespace infrastructure::game

#endif // MATCH_MEMBER_H
