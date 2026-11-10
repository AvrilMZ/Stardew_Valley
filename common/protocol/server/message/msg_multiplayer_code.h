#ifndef COMMON_SERVER_MULTIPLAYER_CODE_MSG_H
#define COMMON_SERVER_MULTIPLAYER_CODE_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class MultiplayerCode : public MessageBase {
    private:
	const std::string code;

    public:
	explicit MultiplayerCode(const std::string &code);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<MultiplayerCode> deserialize(Socket &skt);

	const std::string &get_code() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_MULTIPLAYER_CODE_MSG_H
