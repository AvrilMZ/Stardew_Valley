#ifndef COMMUNITY_SET_DTO_H
#define COMMUNITY_SET_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/community_requirement_dto.h"

namespace Protocol::Server::Message::DTO
{

struct CommunitySet {
	std::string id;
	std::string name;
	bool completed;
	bool claimed;
	std::vector<CommunityRequirement> requirements;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, id);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
		buffer.push_back(static_cast<uint8_t>(completed));
		buffer.push_back(static_cast<uint8_t>(claimed));
		buffer.push_back(static_cast<uint8_t>(requirements.size()));
		for (const auto &requirement : requirements) {
			requirement.serialize(buffer);
		}
	}

	static CommunitySet deserialize(Socket &skt)
	{
		std::string id = Protocol::Helpers::recv_str_with_len(skt);
		std::string name = Protocol::Helpers::recv_str_with_len(skt);
		uint8_t completed_byte = Protocol::Helpers::recv_uint8(skt);
		bool completed = static_cast<bool>(completed_byte);
		uint8_t claimed_byte = Protocol::Helpers::recv_uint8(skt);
		bool claimed = static_cast<bool>(claimed_byte);
		uint8_t requirements_sz = Protocol::Helpers::recv_uint8(skt);
		std::vector<CommunityRequirement> requirements;
		for (uint8_t i = 0; i < requirements_sz; i++) {
			requirements.push_back(
				CommunityRequirement::deserialize(skt));
		}
		return CommunitySet{ id, name, completed, claimed,
				     requirements };
	}

	bool operator==(const CommunitySet &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // COMMUNITY_SET_DTO_H
