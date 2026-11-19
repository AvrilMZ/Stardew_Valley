#ifndef MSG_PLAYER_STATS_H
#define MSG_PLAYER_STATS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

namespace Protocol::Server::Message
{

class PlayerStats : public MessageBase {
    private:
	DTO::Stats stats;

    public:
	explicit PlayerStats(const DTO::Stats &stats);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<PlayerStats> deserialize(Socket &skt);

	const DTO::Stats &get_stats() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_PLAYER_STATS_H
