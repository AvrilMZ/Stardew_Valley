#ifndef MATCH_INFO_H
#define MATCH_INFO_H

#include <string>

#include "common/match_mode.h"
#include "server/core/types.h"
#include "server/infrastructure/game/world_info.h"

namespace infrastructure::game
{

struct MatchInfo {
	core::MatchId id;
	std::string name;
	MatchMode mode;
	WorldInfo world;
};

} // namespace infrastructure::game

#endif // MATCH_INFO_H
