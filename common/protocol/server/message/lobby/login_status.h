#ifndef LOGIN_STATUS_H
#define LOGIN_STATUS_H

#include <cstdint>

namespace Protocol::Server::Message::Lobby
{

enum class LoginStatus : uint8_t {
	OK,
	INVALID_USERNAME,
	ALREADY_CONNECTED, // username en uso al momento de la request
};

} // namespace Protocol::Server::Message::Lobby

#endif // LOGIN_STATUS_H
