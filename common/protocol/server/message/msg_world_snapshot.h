#ifndef COMMON_SNAPSHOT_H
#define COMMON_SNAPSHOT_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/animal_state_dto.h"
#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/mineral_tile_dto.h"
#include "common/protocol/server/message/dto/player_state_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"
#include "common/protocol/server/message/dto/trap_state_dto.h"

namespace Protocol::Server::Message
{

class WorldSnapshot : public MessageBase {
    private:
	DTO::GameTime game_time;
	std::vector<DTO::PlayerState> match_players;
	std::vector<DTO::EnemyState> enemies;
	std::vector<DTO::AnimalState> animals;
	std::vector<DTO::TilledTile> tilled_tiles;
	std::vector<DTO::MineralTile> mineral_tiles;
	std::vector<DTO::TrapState> traps;

    public:
	// Los vectores se reciben por valor: quien construye el snapshot con
	// std::move evita copiar todo el estado del mapa cada tick.
	WorldSnapshot(const DTO::GameTime &game_time,
		      std::vector<DTO::PlayerState> players,
		      std::vector<DTO::EnemyState> enemies,
		      std::vector<DTO::AnimalState> animals,
		      std::vector<DTO::TilledTile> tilled_tiles,
		      std::vector<DTO::MineralTile> mineral_tiles,
		      std::vector<DTO::TrapState> traps);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<WorldSnapshot> deserialize(Socket &skt);

	const DTO::GameTime &get_game_time() const;

	const std::vector<DTO::PlayerState> &get_players() const;

	const std::vector<DTO::EnemyState> &get_enemies() const;

	const std::vector<DTO::AnimalState> &get_animals() const;

	const std::vector<DTO::TilledTile> &get_tilled_tiles() const;

	const std::vector<DTO::MineralTile> &get_mineral_tiles() const;

	const std::vector<DTO::TrapState> &get_traps() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_SNAPSHOT_H
