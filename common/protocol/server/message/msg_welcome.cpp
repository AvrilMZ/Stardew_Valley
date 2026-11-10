#include <cstdint>
#include <memory>
#include <vector>

#include "msg_welcome.h"

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

Welcome::Welcome(uint16_t player_id)
	: MessageBase(Opcode::WELCOME)
	, player_id(player_id)
{
}

std::vector<uint8_t> Welcome::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint16_to_buffer(buffer, player_id);
	return buffer;
}

std::unique_ptr<Welcome> Welcome::deserialize(Socket &skt)
{
	uint16_t player_id = Protocol::Helpers::recv_uint16(skt);
	return std::make_unique<Welcome>(player_id);
}

uint16_t Welcome::get_player_id() const
{
	return player_id;
}

} // namespace Protocol::Server::Message
