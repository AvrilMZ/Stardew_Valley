#ifndef COMMON_SERVER_LIST_WORLDS_MSG_H
#define COMMON_SERVER_LIST_WORLDS_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"

namespace Protocol::Server::Message::Lobby
{

class ListWorlds : public MessageBase {
    private:
	const std::vector<DTO::WorldSummary> worlds;

    public:
	explicit ListWorlds(const std::vector<DTO::WorldSummary> &worlds);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ListWorlds> deserialize(Socket &skt);

	const std::vector<DTO::WorldSummary> &get_worlds() const;
};

} // namespace Protocol::Server::Message::Lobby

#endif // COMMON_SERVER_LIST_WORLDS_MSG_H
