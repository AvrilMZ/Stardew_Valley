#ifndef __SNAPSHOT_BEFORE_H__
#define __SNAPSHOT_BEFORE_H__

#include <vector>

#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"
#include "common/protocol/server/message/dto/trap_state_dto.h"

// What the world looked like before a snapshot, to find what changed.
struct SnapshotBefore {
	std::vector<Protocol::Server::Message::DTO::TilledTile> tilled;
	std::vector<Protocol::Server::Message::DTO::EnemyState> enemies;
	std::vector<Protocol::Server::Message::DTO::TrapState> traps;
	// Only the local player keeps a position across snapshots.
	bool had_local;
	int local_x;
	int local_y;
};

#endif // __SNAPSHOT_BEFORE_H__
