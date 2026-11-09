#ifndef COMMON_SERVER_LOGIN_MSG_H
#define COMMON_SERVER_LOGIN_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/lobby/login_status.h"

namespace Protocol::Server::Message::Lobby
{

class LoginResult : public MessageBase {
    private:
	const LoginStatus status;

    public:
	explicit LoginResult(LoginStatus status);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<LoginResult> deserialize(Socket &skt);

	LoginStatus get_status() const;
};

} // namespace Protocol::Server::Message::Lobby

#endif // COMMON_SERVER_LOGIN_MSG_H
