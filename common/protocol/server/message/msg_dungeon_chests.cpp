#include "msg_dungeon_chests.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

DungeonChests::DungeonChests(const std::vector<DTO::DungeonChestState> &chests)
	: MessageBase(Opcode::DUNGEON_CHESTS)
	, chests(chests)
{
}

std::vector<uint8_t> DungeonChests::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	uint32_t chests_sz = static_cast<uint32_t>(chests.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, chests_sz);
	for (const DTO::DungeonChestState &chest : chests) {
		chest.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<DungeonChests> DungeonChests::deserialize(Socket &skt)
{
	uint32_t chests_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::DungeonChestState> chests;
	for (uint32_t i = 0; i < chests_sz; i++) {
		chests.push_back(DTO::DungeonChestState::deserialize(skt));
	}
	return std::make_unique<DungeonChests>(chests);
}

const std::vector<DTO::DungeonChestState> &DungeonChests::get_chests() const
{
	return chests;
}

} // namespace Protocol::Server::Message
