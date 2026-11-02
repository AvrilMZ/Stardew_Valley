#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include "inventory.h"
#include "player_manager.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Represents the current state of the game world obtained from each snapshot.
class WorldState {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	PlayerManager player_manager;
	GameTime game_time;
	Inventory local_inventory{};
	PlayerStats local_stats{};
	// TileMap map;  -> render map

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	const GameTime &get_game_time() const;
	void update_game_time(const GameTime &snapshot_game_time);

	const PlayerStats &get_stats() const;
	void update_stats(const PlayerStats &new_stats);

	PlayerManager &players();
	const PlayerManager &players() const;

	Inventory &inventory();
	const Inventory &inventory() const;

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
