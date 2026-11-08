#ifndef JOIN_MATCH_STATUS_H
#define JOIN_MATCH_STATUS_H

#include <cstdint>

namespace Protocol::Server::Message::Lobby
{

enum class JoinMatchStatus : uint8_t {
	OK,
	MATCH_NOT_FOUND,
	MATCH_FULL,
};

} // namespace Protocol::Server::Message::Lobby

#endif // JOIN_MATCH_STATUS_H
