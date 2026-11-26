#include <memory>
#include <vector>

#include "msg_move.h"
#include "common/direction.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

Move::Move(common::Direction direction)
	: MessageBase(Opcode::MOVE)
	, direction(direction)
{
}

std::vector<uint8_t> Move::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(direction);
	return buffer;
}

std::unique_ptr<Move> Move::deserialize(Socket &skt)
{
	common::Direction direction = static_cast<common::Direction>(
		Protocol::Helpers::recv_uint8(skt));
	return std::make_unique<Move>(direction);
}

common::Direction Move::get_direction() const
{
	return direction;
}

}
