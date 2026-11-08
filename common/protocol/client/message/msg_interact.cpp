#include <cstdint>
#include <memory>
#include <vector>

#include "msg_interact.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

Interact::Interact(const math::Coordinate &selected_coord)
	: MessageBase(Opcode::INTERACT)
	, selected_coord(selected_coord)
{
}

std::vector<uint8_t> Interact::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	uint32_t x = static_cast<uint32_t>(selected_coord.x);
	uint32_t y = static_cast<uint32_t>(selected_coord.y);
	Protocol::Helpers::add_uint32_to_buffer(buffer, x);
	Protocol::Helpers::add_uint32_to_buffer(buffer, y);
	return buffer;
}

std::unique_ptr<Interact> Interact::deserialize(Socket &skt)
{
	int x = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
	int y = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
	math::Coordinate coordinate{ x, y };
	return std::make_unique<Interact>(coordinate);
}

const math::Coordinate &Interact::get_coordinate() const
{
	return selected_coord;
}

} // namespace Protocol::Client::Message
