#ifndef COMMON_COMMUNITY_STATUS_H
#define COMMON_COMMUNITY_STATUS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/community_set_dto.h"

namespace Protocol::Server::Message
{

class CommunityStatus : public MessageBase {
    private:
	const std::vector<DTO::CommunitySet> sets;

    public:
	explicit CommunityStatus(const std::vector<DTO::CommunitySet> &sets);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<CommunityStatus> deserialize(Socket &skt);

	const std::vector<DTO::CommunitySet> &get_sets() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_COMMUNITY_STATUS_H
