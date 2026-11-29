#include "common/protocol/server/message/msg_world_snapshot.h"

#include <utility>

#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/opcode.h"

namespace Protocol::Server::Message
{

WorldSnapshot::WorldSnapshot(const DTO::GameTime &game_time,
			     std::vector<DTO::PlayerState> players,
			     std::vector<DTO::EnemyState> enemies,
			     std::vector<DTO::AnimalState> animals,
			     std::vector<DTO::TilledTile> tilled_tiles,
			     std::vector<DTO::MineralTile> mineral_tiles,
			     std::vector<DTO::TrapState> traps)
	: MessageBase(Opcode::WORLD_SNAPSHOT)
	, game_time(game_time)
	, match_players(std::move(players))
	, enemies(std::move(enemies))
	, animals(std::move(animals))
	, tilled_tiles(std::move(tilled_tiles))
	, mineral_tiles(std::move(mineral_tiles))
	, traps(std::move(traps))
{
}

std::vector<uint8_t> WorldSnapshot::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	// game time
	game_time.serialize(buffer);
	// players
	uint32_t players_sz = static_cast<uint32_t>(match_players.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, players_sz);
	for (const DTO::PlayerState &player : match_players) {
		player.serialize(buffer);
	}
	// enemies
	uint32_t enemies_sz = static_cast<uint32_t>(enemies.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, enemies_sz);
	for (const DTO::EnemyState &enemy : enemies) {
		enemy.serialize(buffer);
	}
	// animals
	uint32_t animals_sz = static_cast<uint32_t>(animals.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, animals_sz);
	for (const DTO::AnimalState &animal : animals) {
		animal.serialize(buffer);
	}
	// tilled tiles
	uint32_t tilled_sz = static_cast<uint32_t>(tilled_tiles.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, tilled_sz);
	for (const DTO::TilledTile &tilled_tile : tilled_tiles) {
		tilled_tile.serialize(buffer);
	}
	// mineral tiles
	uint32_t mineral_sz = static_cast<uint32_t>(mineral_tiles.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, mineral_sz);
	for (const DTO::MineralTile &mineral_tile : mineral_tiles) {
		mineral_tile.serialize(buffer);
	}
	// traps
	uint32_t traps_sz = static_cast<uint32_t>(traps.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, traps_sz);
	for (const DTO::TrapState &trap : traps) {
		trap.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<WorldSnapshot> WorldSnapshot::deserialize(Socket &skt)
{
	// game time
	DTO::GameTime game_time = DTO::GameTime::deserialize(skt);
	// players
	uint32_t players_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::PlayerState> match_players;
	for (uint32_t i = 0; i < players_sz; i++) {
		match_players.push_back(DTO::PlayerState::deserialize(skt));
	}
	// enemies
	uint32_t enemies_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::EnemyState> enemies;
	for (uint32_t i = 0; i < enemies_sz; i++) {
		enemies.push_back(DTO::EnemyState::deserialize(skt));
	}
	// animals
	uint32_t animals_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::AnimalState> animals;
	for (uint32_t i = 0; i < animals_sz; i++) {
		animals.push_back(DTO::AnimalState::deserialize(skt));
	}
	// tilled tiles
	uint32_t tiles_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::TilledTile> tilled_tiles;
	for (uint32_t i = 0; i < tiles_sz; i++) {
		tilled_tiles.push_back(DTO::TilledTile::deserialize(skt));
	}
	// mineral tiles
	uint32_t mineral_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MineralTile> mineral_tiles;
	for (uint32_t i = 0; i < mineral_sz; i++) {
		mineral_tiles.push_back(DTO::MineralTile::deserialize(skt));
	}
	// traps
	uint32_t traps_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::TrapState> traps;
	for (uint32_t i = 0; i < traps_sz; i++) {
		traps.push_back(DTO::TrapState::deserialize(skt));
	}
	return std::make_unique<WorldSnapshot>(game_time, match_players,
					       enemies, animals, tilled_tiles,
					       mineral_tiles, traps);
}

const DTO::GameTime &WorldSnapshot::get_game_time() const
{
	return game_time;
}

const std::vector<DTO::PlayerState> &WorldSnapshot::get_players() const
{
	return match_players;
}

const std::vector<DTO::EnemyState> &WorldSnapshot::get_enemies() const
{
	return enemies;
}

const std::vector<DTO::AnimalState> &WorldSnapshot::get_animals() const
{
	return animals;
}

const std::vector<DTO::TilledTile> &WorldSnapshot::get_tilled_tiles() const
{
	return tilled_tiles;
}

const std::vector<DTO::MineralTile> &WorldSnapshot::get_mineral_tiles() const
{
	return mineral_tiles;
}

const std::vector<DTO::TrapState> &WorldSnapshot::get_traps() const
{
	return traps;
}

} // namespace Protocol::Server::Message
