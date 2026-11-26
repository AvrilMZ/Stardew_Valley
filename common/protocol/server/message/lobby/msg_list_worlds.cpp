#include "msg_list_worlds.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"

namespace Protocol::Server::Message::Lobby
{

ListWorlds::ListWorlds(const std::vector<DTO::WorldSummary> &worlds)
	: MessageBase(Opcode::LIST_WORLDS)
	, worlds(worlds)
{
}

std::vector<uint8_t> ListWorlds::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	const uint32_t worlds_sz = static_cast<uint32_t>(worlds.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, worlds_sz);
	for (const auto &world_summary : worlds) {
		world_summary.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<ListWorlds> ListWorlds::deserialize(Socket &skt)
{
	const uint32_t worlds_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::WorldSummary> worlds;
	for (uint32_t i = 0; i < worlds_sz; i++) {
		worlds.push_back(DTO::WorldSummary::deserialize(skt));
	}
	return std::make_unique<ListWorlds>(worlds);
}

const std::vector<DTO::WorldSummary> &ListWorlds::get_worlds() const
{
	return worlds;
}

} // namespace Protocol::Server::Message::Lobby
