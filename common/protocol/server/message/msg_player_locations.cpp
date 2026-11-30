#include "msg_player_locations.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

PlayerLocations::PlayerLocations(std::vector<DTO::PlayerLocation> locations)
	: MessageBase(Opcode::PLAYER_LOCATIONS)
	, locations(std::move(locations))
{
}

std::vector<uint8_t> PlayerLocations::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	uint32_t locations_sz = static_cast<uint32_t>(locations.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, locations_sz);
	for (const DTO::PlayerLocation &location : locations) {
		location.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<PlayerLocations> PlayerLocations::deserialize(Socket &skt)
{
	uint32_t locations_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::PlayerLocation> locations;
	for (uint32_t i = 0; i < locations_sz; i++) {
		locations.push_back(DTO::PlayerLocation::deserialize(skt));
	}
	return std::make_unique<PlayerLocations>(std::move(locations));
}

const std::vector<DTO::PlayerLocation> &PlayerLocations::get_locations() const
{
	return locations;
}

} // namespace Protocol::Server::Message
