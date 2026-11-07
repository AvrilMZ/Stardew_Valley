#ifndef MATCH_INFO_H
#define MATCH_INFO_H

#include <string>

#include "server/core/types.h"

namespace infrastructure::game
{

struct MatchInfo {
	core::MatchId id;
	std::string name;
};

} // namespace infrastructure::game

#endif // MATCH_INFO_H
