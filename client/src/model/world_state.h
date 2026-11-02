#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include "inventory.h"
#include "player_manager.h"
#include "common/protocol/server/message/dto/game_time_dto.h"

// Represents the current state of the game world obtained from each snapshot.
class WorldState {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;

	PlayerManager player_manager;
	Inventory local_inventory;
	GameTime game_time;
	// TileMap map;  -> render map

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	void update_game_time(const GameTime &snapshot_game_time);
	const GameTime &get_game_time() const;

	PlayerManager &players();
	const PlayerManager &players() const;

	Inventory &inventory();
	const Inventory &inventory() const;

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
