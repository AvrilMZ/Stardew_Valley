#include "common/protocol/server/message/msg_world_snapshot.h"

#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/opcode.h"

namespace Protocol::Server::Message
{

WorldSnapshot::WorldSnapshot(const DTO::GameTime &game_time,
			     const std::vector<DTO::PlayerState> &players)
	: IMessage(Opcode::WORLD_SNAPSHOT)
	, game_time(game_time)
	, match_players(players)
{
}

std::vector<uint8_t> WorldSnapshot::serialize() const
{
	std::vector<uint8_t> buffer = IMessage::serialize();
	// game time
	game_time.serialize(buffer);
	// players
	uint32_t cant_players = static_cast<uint32_t>(match_players.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, cant_players);
	for (const DTO::PlayerState &player : match_players) {
		player.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<WorldSnapshot> WorldSnapshot::deserialize(Socket &skt)
{
	// game time
	DTO::GameTime game_time = DTO::GameTime::deserialize(skt);
	// players
	uint32_t cant_players = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::PlayerState> match_players;
	for (uint32_t i = 0; i < cant_players; i++) {
		match_players.push_back(DTO::PlayerState::deserialize(skt));
	}
	return std::make_unique<WorldSnapshot>(game_time, match_players);
}

const std::vector<DTO::PlayerState> &WorldSnapshot::get_players() const
{
	return match_players;
}

const DTO::GameTime &WorldSnapshot::get_game_time() const
{
	return game_time;
}

} // namespace Protocol::Server::Message
