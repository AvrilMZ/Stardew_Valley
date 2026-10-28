#include "common/protocol/server/message/msg_world_snapshot.h"

#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/opcode.h"

namespace Protocol::Server::Message
{

WorldSnapshot::WorldSnapshot(const std::vector<PlayerState> &players)
	: IMessage(Opcode::WORLD_SNAPSHOT)
	, match_players(players)
{
}

std::vector<uint8_t> WorldSnapshot::serialize() const
{
	std::vector<uint8_t> buffer = IMessage::serialize();
	uint32_t cant_players = static_cast<uint32_t>(match_players.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, cant_players);
	for (const PlayerState &player : match_players) {
		player.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<WorldSnapshot> WorldSnapshot::deserialize(Socket &skt)
{
	uint32_t cant_players = Protocol::Helpers::recv_uint32(skt);
	std::vector<PlayerState> match_players;
	for (uint32_t i = 0; i < cant_players; i++) {
		match_players.push_back(PlayerState::deserialize(skt));
	}
	return std::make_unique<WorldSnapshot>(match_players);
}

const std::vector<SnapDTO::PlayerState> &WorldSnapshot::get_players() const
{
	return match_players;
}

} // namespace Protocol::Server::Message
