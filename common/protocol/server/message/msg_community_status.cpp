#include "msg_community_status.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

CommunityStatus::CommunityStatus(const std::vector<DTO::CommunitySet> &sets)
	: MessageBase(Opcode::COMMUNITY_STATUS)
	, sets(sets)
{
}

std::vector<uint8_t> CommunityStatus::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(sets.size()));
	for (const auto &set : sets) {
		set.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<CommunityStatus> CommunityStatus::deserialize(Socket &skt)
{
	uint8_t sets_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<DTO::CommunitySet> sets;
	for (uint8_t i = 0; i < sets_sz; i++) {
		sets.push_back(DTO::CommunitySet::deserialize(skt));
	}
	return std::make_unique<CommunityStatus>(sets);
}

const std::vector<DTO::CommunitySet> &CommunityStatus::get_sets() const
{
	return sets;
}

} // namespace Protocol::Server::Message
