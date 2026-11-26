#include "msg_community_status_update.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

CommunityStatusUpdate::CommunityStatusUpdate(
	const std::vector<DTO::CommunitySet> &sets)
	: MessageBase(Opcode::COMMUNITY_STATUS_UPDATE)
	, sets(sets)
{
}

std::vector<uint8_t> CommunityStatusUpdate::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(sets.size()));
	for (const auto &set : sets) {
		set.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<CommunityStatusUpdate>
CommunityStatusUpdate::deserialize(Socket &skt)
{
	uint8_t sets_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<DTO::CommunitySet> sets;
	for (uint8_t i = 0; i < sets_sz; i++) {
		sets.push_back(DTO::CommunitySet::deserialize(skt));
	}
	return std::make_unique<CommunityStatusUpdate>(sets);
}

const std::vector<DTO::CommunitySet> &CommunityStatusUpdate::get_sets() const
{
	return sets;
}

} // namespace Protocol::Server::Message
