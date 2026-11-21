#ifndef COMMUNITY_REQUIREMENT_DTO_H
#define COMMUNITY_REQUIREMENT_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/quality.h"
#include "common/socket.h"
#include "common/community_kill_condition.h"
#include "common/community_requirement_kind.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct CommunityRequirement {
	CommunityRequirementKind kind;
	std::string target_id;
	Quality min_quality;
	uint32_t current;
	uint32_t target;
	CommunityKillCondition condition;
	bool completed;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		buffer.push_back(static_cast<uint8_t>(kind));
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								target_id);
		buffer.push_back(static_cast<uint8_t>(min_quality));
		Protocol::Helpers::add_uint32_to_buffer(buffer, current);
		Protocol::Helpers::add_uint32_to_buffer(buffer, target);
		buffer.push_back(static_cast<uint8_t>(condition));
		buffer.push_back(static_cast<uint8_t>(completed));
	}

	static CommunityRequirement deserialize(Socket &skt)
	{
		CommunityRequirementKind kind =
			static_cast<CommunityRequirementKind>(
				Protocol::Helpers::recv_uint8(skt));
		std::string target_id =
			Protocol::Helpers::recv_str_with_len(skt);
		Quality min_quality = static_cast<Quality>(
			Protocol::Helpers::recv_uint8(skt));
		uint32_t current = Protocol::Helpers::recv_uint32(skt);
		uint32_t target = Protocol::Helpers::recv_uint32(skt);
		CommunityKillCondition condition =
			static_cast<CommunityKillCondition>(
				Protocol::Helpers::recv_uint8(skt));
		uint8_t completed_byte = Protocol::Helpers::recv_uint8(skt);
		bool completed = static_cast<bool>(completed_byte);
		return CommunityRequirement{ kind,     target_id, min_quality,
					     current,  target,	  condition,
					     completed };
	}

	bool operator==(const CommunityRequirement &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // COMMUNITY_REQUIREMENT_DTO_H
