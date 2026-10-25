#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include "player_manager.h"

// Represents the current state of the game world obtained from each snapshot.
class WorldState {
    private:
	PlayerManager player_manager;
	// TileMap map;  -> render map

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	PlayerManager &players();
	const PlayerManager &players() const;

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
