#ifndef JOIN_MATCH_STATUS_H
#define JOIN_MATCH_STATUS_H

#include <cstdint>

namespace Protocol::Server::Message::Lobby
{

enum class JoinMatchStatus : uint8_t {
	OK,
	WORLD_NOT_FOUND,
	MATCH_NOT_FOUND,
	MATCH_FULL,
	PLAYER_NAME_TAKEN,
	NOT_MEMBER,
	ALREADY_MEMBER,
};

} // namespace Protocol::Server::Message::Lobby

#endif // JOIN_MATCH_STATUS_H
