#ifndef MATCH_MEMBER_H
#define MATCH_MEMBER_H

#include <string>

#include "server/core/types.h"

namespace infrastructure::game
{

struct MatchMember {
	core::PlayerId id;
	std::string player_name;
};

} // namespace infrastructure::game

#endif // MATCH_MEMBER_H
