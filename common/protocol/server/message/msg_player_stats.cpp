#include <cstdint>
#include <memory>
#include <vector>

#include "msg_player_stats.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

namespace Protocol::Server::Message
{

PlayerStats::PlayerStats(const DTO::Stats &stats)
	: MessageBase(Opcode::PLAYER_STATS)
	, stats(stats)
{
}

std::vector<uint8_t> PlayerStats::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	stats.serialize(buffer);
	return buffer;
}

std::unique_ptr<PlayerStats> PlayerStats::deserialize(Socket &skt)
{
	DTO::Stats stats = DTO::Stats::deserialize(skt);
	return std::make_unique<PlayerStats>(stats);
}

const DTO::Stats &PlayerStats::get_stats() const
{
	return stats;
}

} // namespace Protocol::Server::Message
