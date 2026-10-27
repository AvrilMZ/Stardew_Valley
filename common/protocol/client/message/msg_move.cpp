#include <memory>
#include <vector>

#include "msg_move.h"
#include "common/direction.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

Move::Move(Direction direction)
	: IMessage(Opcode::MOVE)
	, direction(direction)
{
}

Direction Move::get_direction() const noexcept
{
	return direction;
}

std::vector<uint8_t> Move::serialize() const
{
	std::vector<uint8_t> buffer = IMessage::serialize();
	buffer.push_back(direction);
	return buffer;
}

std::unique_ptr<Move> Move::deserialize(Socket &skt)
{
	Direction direction =
		static_cast<Direction>(Protocol::Helpers::recv_uint8(skt));
	return std::make_unique<Move>(direction);
}

Direction Move::get_direction() const
{
	return direction;
}

}
