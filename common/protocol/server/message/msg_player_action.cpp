#include "msg_player_action.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

PlayerAction::PlayerAction(uint16_t player_id, const std::string &item_id)
	: MessageBase(Opcode::PLAYER_ACTION)
	, player_id(player_id)
	, item_id(item_id)
{
}

std::vector<uint8_t> PlayerAction::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint16_to_buffer(buffer, player_id);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, item_id);
	return buffer;
}

std::unique_ptr<PlayerAction> PlayerAction::deserialize(Socket &skt)
{
	uint16_t player_id = Protocol::Helpers::recv_uint16(skt);
	std::string item_id = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<PlayerAction>(player_id, item_id);
}

uint16_t PlayerAction::get_player_id() const
{
	return player_id;
}

const std::string &PlayerAction::get_item_id() const
{
	return item_id;
}

} // namespace Protocol::Server::Message
