#ifndef COMMON_WELCOME_MSG_H
#define COMMON_WELCOME_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class Welcome : public MessageBase {
    private:
	uint16_t player_id;

    public:
	explicit Welcome(uint16_t player_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Welcome> deserialize(Socket &skt);

	uint16_t get_player_id() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_WELCOME_MSG_H
