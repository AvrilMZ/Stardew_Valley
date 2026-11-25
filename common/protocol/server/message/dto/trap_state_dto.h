#ifndef TRAP_STATE_DTO_H
#define TRAP_STATE_DTO_H

#include <cstdint>
#include <vector>

#include "common/direction.h"
#include "common/socket.h"
#include "common/trap_type.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct TrapState {
	math::Coordinate coordinate;
	TrapType type{ TrapType::FloorSpikes };
	bool active{ false };
	common::Direction direction{ common::Direction::DOWN };

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		buffer.push_back(static_cast<uint8_t>(type));
		buffer.push_back(static_cast<uint8_t>(active));
		buffer.push_back(static_cast<uint8_t>(direction));
	}

	static TrapState deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		uint8_t type = Protocol::Helpers::recv_uint8(skt);
		uint8_t active = Protocol::Helpers::recv_uint8(skt);
		uint8_t direction = Protocol::Helpers::recv_uint8(skt);
		return TrapState{ math::Coordinate(x, y),
				  static_cast<TrapType>(type),
				  static_cast<bool>(active),
				  static_cast<common::Direction>(direction) };
	}

	bool operator==(const TrapState &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // TRAP_STATE_DTO_H
