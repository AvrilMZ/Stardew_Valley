#ifndef DUNGEON_CHEST_STATE_DTO_H
#define DUNGEON_CHEST_STATE_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct DungeonChestState {
	math::Coordinate coordinate;
	bool opened{ false };

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		buffer.push_back(static_cast<uint8_t>(opened));
	}

	static DungeonChestState deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		uint8_t opened = Protocol::Helpers::recv_uint8(skt);
		return DungeonChestState{ math::Coordinate(x, y),
					  static_cast<bool>(opened) };
	}

	bool operator==(const DungeonChestState &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // DUNGEON_CHEST_STATE_DTO_H
