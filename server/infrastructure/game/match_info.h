#ifndef MATCH_INFO_H
#define MATCH_INFO_H

#include <string>

#include "common/match_mode.h"
#include "server/core/types.h"

namespace infrastructure::game
{

struct MatchInfo {
	core::MatchId id;
	std::string name;
	MatchMode mode;
	std::string world;
	uint32_t max_players;
};

} // namespace infrastructure::game

#endif // MATCH_INFO_H
