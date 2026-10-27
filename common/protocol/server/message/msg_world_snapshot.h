#ifndef COMMON_SNAPSHOT_H
#define COMMON_SNAPSHOT_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/snapshot_dtos/player_state_dto.h"

namespace Protocol::Server::Message
{

class WorldSnapshot : public IMessage {
    private:
	using PlayerState = SnapDTO::PlayerState;
	std::vector<PlayerState> match_players;

    public:
	explicit WorldSnapshot(const std::vector<PlayerState> &players);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<WorldSnapshot> deserialize(Socket &skt);

	const std::vector<PlayerState> &get_players() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_SNAPSHOT_H
