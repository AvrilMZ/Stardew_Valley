#ifndef COMMON_CLIENT_LOGIN_MSG_H
#define COMMON_CLIENT_LOGIN_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class Login : public MessageBase {
    private:
	const std::string username;

    public:
	explicit Login(const std::string &username);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Login> deserialize(Socket &skt);

	const std::string &get_username() const;
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_CLIENT_LOGIN_MSG_H
